// Starting the window, and the one command that runs without one.
//
// --check reads the files, builds every model and prints what came out. It needs no display, so a
// machine with none can still say whether the log is being read the way it should be. --shot
// writes the window to a PNG file once it has been drawn and then closes, which is how the page
// itself is looked at on such a machine. --pointer puts the pointer somewhere on the page before
// the grab, and with a third number presses, drags that far sideways and lets go; given more than
// once it works through them one after another, so a run of clicks can be made.

#include <QDir>
#include <QElapsedTimer>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QIcon>
#include <QImage>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QKeyEvent>
#include <QMap>
#include <QMouseEvent>
#include <QPlatformSurfaceEvent>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QStyleHints>
#include <QTextStream>
#include <QTimer>

#include <atomic>
#include <cstdio>
#include <memory>

#ifdef Q_OS_WIN
#include <dwmapi.h>
#endif

#include "timelog/civil.hpp"
#include "timelog/controller.hpp"
#include "timelog/source.hpp"
#include "timelog/store.hpp"

namespace
{

// The Basic style draws a control as a plain square in the colours of the palette, so with the
// page's own colours and one monospaced face the window reads as a text editor in a terminal.
void chooseStyle()
{
   QQuickStyle::setStyle("Basic");
#if QT_VERSION >= QT_VERSION_CHECK(6, 8, 0)
   // The page is black, and the platform paints the window in its dark colours until the first
   // frame of the page is drawn.
   QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Dark);
#endif
}

// The face the page is set in is carried in the binary rather than looked for among the fonts of
// the system, so the start never reads the name of every font installed, and the page looks the
// same on a machine that does not have it.
void loadFaces()
{
   const QDir faces(QStringLiteral(":/fonts"));
   for (const auto &name : faces.entryList(QDir::Files)) QFontDatabase::addApplicationFont(faces.filePath(name));
}

#ifdef Q_OS_WIN
// Windows shows a new window white until its first frame is presented, so the window is cloaked
// until then. A cloaked window is drawn as usual and only kept off the screen.
//
// Qt can put a new native window in the place of the first, as it does when it settles on another
// way of drawing, and the new one would be shown white in turn. So every native window is cloaked
// as it is made, and uncovered only by a frame begun after that, never by one that was still on its
// way to the window it replaced.
//
// A frame that has been presented is not yet on the screen. The desktop takes it in on its next
// pass, a few milliseconds later, and later still where it is copied to a screen driven by another
// graphics card than the one that drew it. A window uncovered before then is shown white
// meanwhile, so the first frame of each native window is waited for until the desktop has it.
class Cloak : public QObject
{
   public:
   explicit Cloak(QQuickWindow *window)
       : QObject(window)
       , theWindow(window)
   {
      // A frame takes note of the window it began on, on the thread that draws it.
      connect(window, &QQuickWindow::beforeFrameBegin, this, [this] { theFrameCover = theCover.load(); }, Qt::DirectConnection);
      connect(window, &QQuickWindow::frameSwapped, this, [this]
              {
         const int cover = theFrameCover;
         if (cover != theFlushedCover)
         {
            theFlushedCover = cover;
            DwmFlush();
         }
         QMetaObject::invokeMethod(this, [this, cover] { uncover(cover); }, Qt::QueuedConnection); }, Qt::DirectConnection);
      window->installEventFilter(this);
      if (window->handle() != nullptr) cover();
      else window->create();
   }

   bool eventFilter(QObject *, QEvent *event) override
   {
      if (event->type() == QEvent::PlatformSurface && static_cast<QPlatformSurfaceEvent *>(event)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated) cover();
      return false;
   }

   private:
   void cloak(bool cloaked)
   {
      const BOOL held = cloaked ? TRUE : FALSE;
      DwmSetWindowAttribute(reinterpret_cast<HWND>(theWindow->winId()), DWMWA_CLOAK, &held, sizeof(held));
   }

   void cover()
   {
      theCover += 1;
      theCovered = true;
      cloak(true);
   }

   void uncover(int cover)
   {
      if (!theCovered || cover != theCover) return;
      theCovered = false;
      cloak(false);
   }

   QQuickWindow *theWindow;
   // Counts the native windows cloaked so far, which of them the frame being drawn began on, and
   // the last whose first frame was waited for. The last two belong to the thread that draws.
   std::atomic<int> theCover = 0;
   int theFrameCover = 0;
   int theFlushedCover = 0;
   bool theCovered = false;
};
#endif

// Presses a key on the page before it is grabbed, so a key that has to reach the page through
// whatever was clicked before it can be checked on a machine with no keyboard either.
void pressKey(QQuickWindow *window, const QString &said)
{
   // A key with no letter of its own is named instead, since a page that is answered with return
   // or escape cannot be driven by letters alone.
   static const QMap<QString, int> named = {
      { QStringLiteral("return"), Qt::Key_Return },
      { QStringLiteral("enter"), Qt::Key_Enter },
      { QStringLiteral("escape"), Qt::Key_Escape },
      { QStringLiteral("tab"), Qt::Key_Tab },
      { QStringLiteral("space"), Qt::Key_Space },
      { QStringLiteral("period"), Qt::Key_Period },
      { QStringLiteral("home"), Qt::Key_Home },
      { QStringLiteral("end"), Qt::Key_End },
      { QStringLiteral("up"), Qt::Key_Up },
      { QStringLiteral("down"), Qt::Key_Down },
      { QStringLiteral("left"), Qt::Key_Left },
      { QStringLiteral("right"), Qt::Key_Right },
   };

   int key = 0;
   QString text;
   Qt::KeyboardModifiers held = Qt::NoModifier;

   // A caret in front of the key is the control modifier, which is how the one key that takes it
   // is written on the button that carries it.
   QString wanted = said;
   if (wanted.size() > 1 && wanted.startsWith(QLatin1Char('^')))
   {
      held |= Qt::ControlModifier;
      wanted = wanted.mid(1);
   }

   if (wanted.size() == 1)
   {
      key = wanted.at(0).toUpper().unicode();
      text = wanted;
      // A capital is the shifted key, which is the only way to reach one from here.
      if (wanted.at(0).isUpper()) held |= Qt::ShiftModifier;
   }
   else
   {
      key = named.value(wanted.toLower(), 0);
      // A named key that types a character carries it, so a field takes it as typed.
      if (key == Qt::Key_Period) text = QStringLiteral(".");
      if (key == Qt::Key_Space) text = QStringLiteral(" ");
   }
   if (key == 0) return;

   QKeyEvent down(QEvent::KeyPress, key, held, text);
   QCoreApplication::sendEvent(window, &down);
   QKeyEvent up(QEvent::KeyRelease, key, held, text);
   QCoreApplication::sendEvent(window, &up);
}

// Puts the pointer on the page before it is grabbed, so the hover and the drag can be looked at on
// a machine that has no mouse. A third number presses at the spot, drags that far sideways and
// lets go, which is how the panning is checked. A fourth number, where it is there and not zero,
// says the right button rather than the left.
void pointAt(QQuickWindow *window, const QList<qreal> &at)
{
   const Qt::MouseButton button = at.size() > 3 && at[3] != 0 ? Qt::RightButton : Qt::LeftButton;
   const QPointF where(at[0], at[1]);
   const auto send = [window](QEvent::Type type, const QPointF &spot, Qt::MouseButton button, Qt::MouseButtons held)
   {
      QMouseEvent event(type, spot, window->mapToGlobal(spot), button, held, Qt::NoModifier);
      QCoreApplication::sendEvent(window, &event);
   };

   send(QEvent::MouseMove, where, Qt::NoButton, Qt::NoButton);
   if (at.size() < 3) return;

   const QPointF to = where + QPointF(at[2], 0);
   send(QEvent::MouseButtonPress, where, button, button);
   send(QEvent::MouseMove, to, Qt::NoButton, button);
   send(QEvent::MouseButtonRelease, to, button, Qt::NoButton);
   send(QEvent::MouseMove, to, Qt::NoButton, Qt::NoButton);
}

int check()
{
   QTextStream out(stdout);

   // A log kept on a server is read only through the window, which holds its files in memory.
   timelog::Store store(timelog::readSource(timelog::Controller::sourcePath()).directory);
   store.reload();

   out << "directory  " << QString::fromStdString(store.where()) << "\n";
   if (!store.error().empty())
   {
      out << "error      " << QString::fromStdString(store.error()) << "\n";
      return 1;
   }

   const std::string today = timelog::Store::todayString();
   out << "entries    " << static_cast<int>(store.entries().size()) << "\n";

   // The day shown is the last one the log has anything on, so a fixture that stops before today
   // still says something.
   std::string date;
   for (const auto &entry : store.entries())
      if (entry.date <= today && entry.date > date) date = entry.date;
   if (date.empty()) date = today;

   out << "day        " << QString::fromStdString(date) << "\n";

   int logged = 0;
   for (const auto &entry : store.entries())
      if (entry.date == date) logged += entry.minutes;
   out << "logged     " << QString::fromStdString(timelog::spanText(logged)) << "\n";

   return 0;
}

}  // namespace

int main(int argc, char *argv[])
{
   QString shot;
   int settle = 0;
   QList<QList<qreal>> pointers;
   QStringList keys;
   for (int at = 1; at < argc; ++at)
   {
      const QString said = QString::fromLocal8Bit(argv[at]);
      if (said == "--check") return check();
      if (said == "--shot" && at + 1 < argc) shot = QString::fromLocal8Bit(argv[at + 1]);
      if (said == "--settle" && at + 1 < argc) settle = QString::fromLocal8Bit(argv[at + 1]).toInt();
      if (said == "--pointer")
      {
         QList<qreal> held;
         while (at + 1 < argc && held.size() < 4)
         {
            bool read = false;
            const qreal one = QString::fromLocal8Bit(argv[at + 1]).toDouble(&read);
            if (!read) break;
            held.append(one);
            at += 1;
         }
         if (held.size() >= 2) pointers.append(held);
      }
      if (said == "--key" && at + 1 < argc)
      {
         keys.append(QString::fromLocal8Bit(argv[at + 1]));
         pointers.append(QList<qreal> {});
         at += 1;
      }
   }

   QGuiApplication application(argc, argv);
   application.setApplicationName("timelog");
   application.setOrganizationName("timelog");
   application.setWindowIcon(QIcon(":/timelog.png"));

   chooseStyle();
   loadFaces();

   QQmlApplicationEngine engine;

   // A page that will not load otherwise says nothing at all and the window simply never opens,
   // which is a long way to walk back from a blank screen.
   QObject::connect(&engine, &QQmlEngine::warnings, &application, [](const QList<QQmlError> &said)
                    {
      for (const auto &one : said) std::fprintf(stderr, "%s\n", qPrintable(one.toString())); });
   QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &application, []
                    { QCoreApplication::exit(1); },
                    Qt::QueuedConnection);
   engine.loadFromModule("Timelog", "Main");

   if (engine.rootObjects().isEmpty()) return 1;

   auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
   if (window == nullptr) return 1;

#ifdef Q_OS_WIN
   new Cloak(window);
#endif
   window->show();

   if (!shot.isEmpty())
   {
      // The grab has to wait for a frame to have been drawn, so it hangs off the frames the window
      // reports rather than off a timer of its own. Each pointer is put on the page on a frame of
      // its own, and the grab comes a frame after the last of them, once what they changed has
      // been drawn.
      auto frame = std::make_shared<int>(0);
      auto settled = std::make_shared<QElapsedTimer>();
      QObject::connect(
          window, &QQuickWindow::afterRendering, &application, [window, shot, pointers, keys, frame, settle, settled]
          {
            const int at = (*frame)++;
            if (at < pointers.size())
            {
               // An empty entry stands for a key press, in the order the flags were given.
               if (pointers.at(at).isEmpty())
               {
                  int which = 0;
                  for (int before = 0; before < at; ++before)
                     if (pointers.at(before).isEmpty()) which += 1;
                  if (which < keys.size()) pressKey(window, keys.at(which));
               }
               else
               {
                  pointAt(window, pointers.at(at));
               }
               window->update();
               return;
            }
            if (at == pointers.size() && !pointers.isEmpty())
            {
               window->update();
               return;
            }
            // Anything the page set going of its own accord, a request above all, is given its
            // time to come back before the page is grabbed. The time counts from the first frame
            // that could be grabbed, however often the page is drawn while it runs.
            if (settle > 0 && !settled->isValid())
            {
               settled->start();
               QTimer::singleShot(settle, window, [window] { window->update(); });
               return;
            }
            if (settle > 0 && !settled->hasExpired(settle)) return;
            const QImage held = window->grabWindow();
            if (!held.save(shot)) QCoreApplication::exit(1);
            else QCoreApplication::quit(); },
          Qt::QueuedConnection
      );
   }

   return application.exec();
}
