// Starting the window, and the one command that runs without one.
//
// --check reads the files, builds every model and prints what came out. It needs no display, so a
// machine with none can still say whether the log is being read the way it should be. --shot
// writes the window to a PNG file once it has been drawn and then closes, which is how the page
// itself is looked at on such a machine. --date opens on a day other than today, and --view on
// where the time went, the chart or the report rather than the day. --pointer puts the pointer somewhere on
// the page before the grab, and with a third number presses, drags that far sideways and lets go;
// given more than once it works through them one after another, so a run of clicks can be made.

#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QLibraryInfo>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QKeyEvent>
#include <QMap>
#include <QMouseEvent>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QTextStream>
#include <QTimer>

#include <cstdio>
#include <memory>

#include "timelog/breakdown.hpp"
#include "timelog/civil.hpp"
#include "timelog/day.hpp"
#include "timelog/store.hpp"

namespace
{

// The Fluent style ships with Qt 6.8 and later, and gives the same look on every platform. A
// build of Qt without it falls back to the one style that is always there.
void chooseStyle()
{
   const QDir styles(QLibraryInfo::path(QLibraryInfo::QmlImportsPath) + "/QtQuick/Controls");
   const bool fluent = styles.exists("FluentWinUI3");
   QQuickStyle::setStyle(fluent ? "FluentWinUI3" : "Basic");
   QQuickStyle::setFallbackStyle("Basic");
}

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
   }
   if (key == 0) return;

   QKeyEvent down(QEvent::KeyPress, key, held, text);
   QCoreApplication::sendEvent(window, &down);
   QKeyEvent up(QEvent::KeyRelease, key, held, text);
   QCoreApplication::sendEvent(window, &up);
}

// Puts the pointer on the page before it is grabbed, so the hover and the drag can be looked at on
// a machine that has no mouse. A third number presses at the spot, drags that far sideways and
// lets go, which is how the panning is checked.
void pointAt(QQuickWindow *window, const QList<qreal> &at)
{
   const QPointF where(at[0], at[1]);
   const auto send = [window](QEvent::Type type, const QPointF &spot, Qt::MouseButton button, Qt::MouseButtons held)
   {
      QMouseEvent event(type, spot, window->mapToGlobal(spot), button, held, Qt::NoModifier);
      QCoreApplication::sendEvent(window, &event);
   };

   send(QEvent::MouseMove, where, Qt::NoButton, Qt::NoButton);
   if (at.size() < 3) return;

   const QPointF to = where + QPointF(at[2], 0);
   send(QEvent::MouseButtonPress, where, Qt::LeftButton, Qt::LeftButton);
   send(QEvent::MouseMove, to, Qt::NoButton, Qt::LeftButton);
   send(QEvent::MouseButtonRelease, to, Qt::LeftButton, Qt::NoButton);
   send(QEvent::MouseMove, to, Qt::NoButton, Qt::NoButton);
}

int check()
{
   QTextStream out(stdout);

   timelog::Store store(timelog::Store::homeFromEnvironment());
   store.reload();

   out << "directory  " << QString::fromStdString(store.directory()) << "\n";
   if (!store.error().empty())
   {
      out << "error      " << QString::fromStdString(store.error()) << "\n";
      return 1;
   }

   const std::string today = timelog::Store::todayString();
   out << "boxes      " << static_cast<int>(store.config().boxes.size()) << "\n";
   out << "entries    " << static_cast<int>(store.entries().size()) << "\n";
   out << "tasks      " << static_cast<int>(store.tasks().size()) << "\n";

   // The day shown is the last one the log has anything on that is not still to come, so a
   // fixture that stops before today still says something.
   std::string date;
   for (const auto &entry : store.entries())
      if (entry.date <= today && entry.date > date) date = entry.date;
   if (date.empty()) date = today;

   out << "day        " << QString::fromStdString(date) << "\n";

   const timelog::DayState state = timelog::readDay(store.config(), store.entries(), date);
   for (const auto &box : state.boxes)
   {
      out << "  box      " << QString::fromStdString(box.label).leftJustified(10)
          << QString::fromStdString(timelog::spanText(box.logged)) << " / "
          << QString::fromStdString(timelog::spanText(box.wants)) << "\n";
   }

   const std::vector<timelog::TimelineRow> rows = timelog::timeline(store.config(), store.entries(), date);
   out << "rows       " << static_cast<int>(rows.size()) << "\n";

   const std::vector<timelog::AheadRow> rest =
       timelog::ahead(store.config(), store.entries(), store.tasks(), date, timelog::Store::minuteNow());
   out << "ahead      " << static_cast<int>(rest.size()) << "\n";

   std::string first;
   std::string last;
   timelog::periodOf(date, timelog::Period::Month, &first, &last);
   const timelog::Breakdown where = timelog::breakdownOf(store.entries(), first, last);
   out << "where      " << where.days << " days, " << static_cast<int>(where.groups.size()) << " groups, "
       << QString::fromStdString(timelog::spanText(where.minutes)) << " logged\n";

   return 0;
}

}  // namespace

int main(int argc, char *argv[])
{
   QString shot;
   QString date;
   int settle = 0;
   QString view;
   QList<QList<qreal>> pointers;
   QStringList keys;
   for (int at = 1; at < argc; ++at)
   {
      const QString said = QString::fromLocal8Bit(argv[at]);
      if (said == "--check") return check();
      if (said == "--shot" && at + 1 < argc) shot = QString::fromLocal8Bit(argv[at + 1]);
      if (said == "--date" && at + 1 < argc) date = QString::fromLocal8Bit(argv[at + 1]);
      if (said == "--view" && at + 1 < argc) view = QString::fromLocal8Bit(argv[at + 1]);
      if (said == "--settle" && at + 1 < argc) settle = QString::fromLocal8Bit(argv[at + 1]).toInt();
      if (said == "--pointer")
      {
         QList<qreal> held;
         while (at + 1 < argc && held.size() < 3)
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

   if (timelog::Store::homeFromEnvironment().empty())
   {
      std::fprintf(stderr, "timelog: LOGS_HOME is not set\n");
      return 1;
   }

   chooseStyle();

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

   if (!date.isEmpty())
   {
      QObject *held = window->property("controller").value<QObject *>();
      if (held != nullptr) held->setProperty("date", date);
   }

   if (!view.isEmpty())
   {
      const QStringList names = { "day", "where", "chart", "report" };
      const int at = static_cast<int>(names.indexOf(view));
      if (at >= 0) window->setProperty("page", at);
   }

   if (!shot.isEmpty())
   {
      // The grab has to wait for a frame to have been drawn, so it hangs off the frames the window
      // reports rather than off a timer of its own. Each pointer is put on the page on a frame of
      // its own, and the grab comes a frame after the last of them, once what they changed has
      // been drawn.
      auto frame = std::make_shared<int>(0);
      auto settled = std::make_shared<bool>(false);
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
            // time to come back before the page is grabbed.
            if (settle > 0 && !*settled)
            {
               *settled = true;
               QTimer::singleShot(settle, window, [window] { window->update(); });
               return;
            }
            const QImage held = window->grabWindow();
            if (!held.save(shot)) QCoreApplication::exit(1);
            else QCoreApplication::quit(); },
          Qt::QueuedConnection
      );
   }

   return application.exec();
}
