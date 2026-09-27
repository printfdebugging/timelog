#include "timelog/day.hpp"

#include "timelog/civil.hpp"

#include <algorithm>
#include <set>

namespace timelog
{

namespace
{

// The box the entry belongs to on that day, and nothing where no box that holds asks for it. A
// box the day does not hold is not there to be matched, so time under its group on such a day is
// time nothing claimed.
std::optional<int> boxOf(const Config &config, const std::string &text, const std::string &date)
{
   for (size_t at = 0; at < config.boxes.size(); ++at)
   {
      if (!boxOnDay(config.boxes[at], date)) continue;
      const std::vector<std::string> &match = config.matchOf(config.boxes[at]);
      if (!match.empty() && matchesAny(text, match)) return static_cast<int>(at);
   }
   return std::nullopt;
}

}  // namespace

bool boxOnDay(const Box &box, const std::string &date)
{
   return comesRoundOn(box.days, date);
}

int askedOver(const Box &box, const std::string &first, const std::string &last)
{
   if (first.empty() || last.empty() || first > last) return 0;
   const int size = Config::minutesOf(box);
   int held = 0;
   for (std::string day = first; day <= last; day = shiftDate(day, 1))
      if (boxOnDay(box, day)) held += size;
   return held;
}

DayState readDay(const Config &config, const std::vector<Entry> &entries, const std::string &date)
{
   DayState held;
   // A box the day does not hold is not one of the day's boxes at all, so the place a box takes
   // in the day is not the place it takes in the configuration.
   std::vector<int> place(config.boxes.size(), -1);
   for (size_t at = 0; at < config.boxes.size(); ++at)
   {
      if (!boxOnDay(config.boxes[at], date)) continue;
      place[at] = static_cast<int>(held.boxes.size());

      BoxState box;
      box.index = static_cast<int>(at);
      box.label = config.labelOf(config.boxes[at]);
      // One day of the same sum a period is worked out with, so what a box is asked for has the
      // one meaning wherever it is asked.
      box.wants = askedOver(config.boxes[at], date, date);
      held.boxes.push_back(box);
   }

   for (const auto &entry : entries)
   {
      if (entry.date != date) continue;
      const std::optional<int> mine = boxOf(config, entry.text, date);
      if (mine.has_value())
      {
         BoxState &box = held.boxes[static_cast<size_t>(place[static_cast<size_t>(*mine)])];
         box.logged += entry.minutes;
         box.lines.push_back(entry);
      }
      else
      {
         held.loose.push_back(entry);
      }
   }

   for (auto &box : held.boxes)
   {
      if (box.logged >= box.wants)
         box.status = BoxStatus::Done;
      else if (box.logged > 0)
         box.status = BoxStatus::Running;
      else
         box.status = BoxStatus::NotStarted;

      held.logged += box.logged;
      held.owed += std::max(0, box.wants - box.logged);

      if (!held.running.has_value() && box.status == BoxStatus::Running) held.running = box.index;
      if (!held.next.has_value() && box.logged < box.wants) held.next = box.index;
   }

   return held;
}

std::map<int, bool> judge(const Config &config, const std::vector<Entry> &entries, const std::string &date)
{
   std::map<int, bool> verdicts;

   for (const auto &entry : entries)
   {
      if (entry.date != date) continue;

      // A box takes over the moment its own work begins, whatever the order says, because a day
      // that exercises before it works is a day that went differently rather than one that went
      // wrong. What the box it interrupted did not ask for at all is what wears the cross.
      if (boxOf(config, entry.text, date).has_value())
      {
         verdicts.emplace(entry.line, true);
         continue;
      }
      if (matchesAny(entry.text, config.natural)) continue;
      verdicts.emplace(entry.line, false);
   }

   return verdicts;
}

std::vector<TimelineRow> timeline(const Config &config, const std::vector<Entry> &entries, const std::string &date)
{
   const DayState state = readDay(config, entries, date);
   const std::map<int, bool> verdicts = judge(config, entries, date);

   // Every entry of the day, with the box it belongs to beside it. A box names itself the first
   // time one of its entries is reached, so an entry never moves to sit next to its box.
   struct Item
   {
      Entry entry;
      std::optional<int> box;
   };

   std::vector<Item> items;
   for (size_t at = 0; at < state.boxes.size(); ++at)
      for (const auto &entry : state.boxes[at].lines) items.push_back(Item { entry, static_cast<int>(at) });
   for (const auto &entry : state.loose) items.push_back(Item { entry, std::nullopt });

   // An entry stands at the minute of its own stamp, which for one that ran through midnight is
   // not what its start plus its length comes to.
   std::stable_sort(items.begin(), items.end(), [](const Item &one, const Item &other)
                    { return endedAt(one.entry) < endedAt(other.entry); });

   std::vector<TimelineRow> rows;
   std::set<int> named;
   std::optional<int> open;
   int filled = 0;
   int opened = 0;

   for (size_t at = 0; at < items.size(); ++at)
   {
      const Item &item = items[at];
      const Item *after = at + 1 < items.size() ? &items[at + 1] : nullptr;

      if (item.box.has_value() && named.count(*item.box) == 0)
      {
         named.insert(*item.box);
         const BoxState &box = state.boxes[static_cast<size_t>(*item.box)];

         TimelineRow row;
         row.kind = TimelineRow::Kind::Box;
         row.boxIndex = box.index;
         row.label = box.label;
         row.logged = box.logged;
         row.wants = box.wants;
         row.status = box.status;
         row.opens = !box.lines.empty();
         row.current = state.running.has_value() && *state.running == box.index;
         rows.push_back(row);

         // The place a box takes in the day, which is not the place it takes in the
         // configuration once a box that does not hold today has been left out.
         open = *item.box;
         filled = 0;
         opened = item.entry.start;
      }

      if (open.has_value() && item.box.has_value() && *item.box == *open) filled += item.entry.minutes;

      // Its own work keeps a box open however far past its size that runs. Anything else keeps it
      // open only while the box still owes time and the window it was given has not passed.
      bool stays = false;
      if (open.has_value() && after != nullptr)
      {
         const bool afterNamesABox = after->box.has_value() && named.count(*after->box) == 0;
         if (!afterNamesABox)
         {
            const int wants = state.boxes[static_cast<size_t>(*open)].wants;
            const bool afterIsMine = after->box.has_value() && *after->box == *open;
            stays = afterIsMine || (filled < wants && endedAt(after->entry) <= opened + wants);
         }
      }
      const bool closes = open.has_value() && !stays;

      TimelineRow row;
      row.kind = TimelineRow::Kind::LogEntry;
      row.line = item.entry.line;
      row.text = item.entry.text;
      row.endMinute = endedAt(item.entry);
      row.minutes = item.entry.minutes;
      row.slack = item.entry.slack;
      row.boxIndex = item.box.value_or(-1);

      const auto found = verdicts.find(item.entry.line);
      if (found == verdicts.end())
         row.verdict = Verdict::None;
      else
         row.verdict = found->second ? Verdict::Good : Verdict::Bad;

      if (!open.has_value())
         row.edge = TimelineRow::Edge::None;
      else if (closes)
         row.edge = TimelineRow::Edge::Close;
      else
         row.edge = TimelineRow::Edge::Open;

      rows.push_back(row);

      if (closes)
      {
         open.reset();
         filled = 0;
      }
   }

   // Then the boxes nothing has been written against yet, in their own order.
   for (size_t at = 0; at < state.boxes.size(); ++at)
   {
      if (named.count(static_cast<int>(at)) != 0) continue;
      const BoxState &box = state.boxes[at];
      TimelineRow row;
      row.kind = TimelineRow::Kind::Box;
      row.boxIndex = box.index;
      row.label = box.label;
      row.logged = box.logged;
      row.wants = box.wants;
      row.status = box.status;
      row.opens = false;
      row.current = state.running.has_value() && *state.running == box.index;
      rows.push_back(row);
   }

   return rows;
}

std::vector<AheadRow> pinsOfDay(const std::vector<Task> &tasks, const std::string &date)
{
   std::vector<AheadRow> found;
   for (const auto &task : tasks)
   {
      if (task.at.empty() || task.done || !taskOnDay(task, date)) continue;
      AheadRow row;
      row.at = minuteOfReading(task.at);
      row.label = task.text;
      row.pinned = true;
      found.push_back(row);
   }
   std::stable_sort(found.begin(), found.end(), [](const AheadRow &one, const AheadRow &other)
                    { return one.at < other.at; });
   return found;
}

std::vector<AheadRow> ahead(const Config &config, const std::vector<Entry> &entries, const std::vector<Task> &tasks, const std::string &date, int now)
{
   std::vector<AheadRow> pins = pinsOfDay(tasks, date);
   size_t pin = 0;
   int cursor = now;
   std::vector<AheadRow> rest;

   // The first box is the anchor the rest of the day follows, so what is still to come starts
   // after it.
   for (size_t index = 1; index < config.boxes.size(); ++index)
   {
      const Box &box = config.boxes[index];
      if (!boxOnDay(box, date)) continue;
      const std::vector<std::string> &match = config.matchOf(box);

      int done = 0;
      for (const auto &entry : entries)
         if (entry.date == date && !match.empty() && matchesAny(entry.text, match)) done += entry.minutes;

      int owed = Config::minutesOf(box) - done;
      while (owed > 0)
      {
         while (pin < pins.size() && pins[pin].at <= cursor) pin += 1;

         if (pin < pins.size() && pins[pin].at < cursor + owed)
         {
            const int piece = pins[pin].at - cursor;
            if (piece > 0)
            {
               AheadRow row;
               row.at = cursor;
               row.label = config.labelOf(box);
               row.minutes = piece;
               rest.push_back(row);
               owed -= piece;
               cursor = pins[pin].at;
            }
            rest.push_back(pins[pin]);
            pin += 1;
            continue;
         }

         AheadRow row;
         row.at = cursor;
         row.label = config.labelOf(box);
         row.minutes = owed;
         rest.push_back(row);
         cursor += owed;
         owed = 0;
      }
   }

   for (; pin < pins.size(); ++pin) rest.push_back(pins[pin]);
   return rest;
}

}  // namespace timelog
