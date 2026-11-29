#include "Menu.hpp"
#include <iomanip>
#include <iostream>
#include <map>
#include "Alerts.hpp"
#include "CsvParser.hpp"
#include "DateUtil.hpp"
#include "Display.hpp"
#include "Loader.hpp"
#include "Stats.hpp"

namespace {
using Action = void (*)(Session&);

std::string prompt(Session& s, const std::string& text) {
    s.out << text;
    std::string line;
    std::getline(s.in, line);
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}

std::optional<std::string> promptDate(Session& s, const std::string& label) {
    std::string date = prompt(s, label + " (YYYY-MM-DD): ");
    if (isValidDate(date)) return date;
    s.out << "Invalid date.\n";
    return std::nullopt;
}

std::optional<Reading> promptReading(Session& s) {
    s.out << "Format: date,time,tank,temp,salinity,ph,alk,calcium,magnesium,nitrate,phosphate\n";
    std::optional<Reading> r = parseReading(prompt(s, "Row: "));
    if (!r) s.out << "Invalid row: check the format and values.\n";
    return r;
}

const char* insertMessage(InsertResult result) {
    switch (result) {
        case InsertResult::NewDay: return "Added as a new day.\n";
        case InsertResult::Retest: return "Chained as a retest for that day.\n";
        case InsertResult::Duplicate: return "Rejected: a test already exists at that date and time.\n";
        default: return "Rejected: date is older than the history window.\n";
    }
}

// Brightwell: never mix Reef Code A and B; dose them at least 60 seconds apart.
bool dosesBothReefCodeParts(const std::vector<DoseCommand>& doses) {
    bool alk = false, calcium = false;
    for (const DoseCommand& d : doses) {
        alk = alk || d.param == Param::Alk;
        calcium = calcium || d.param == Param::Calcium;
    }
    return alk && calcium;
}

void printDoses(Session& s, const Reading& r) {
    std::vector<DoseCommand> doses = dosingFor(r, s.gallons);
    if (doses.empty()) s.out << "No dosing needed.\n";
    for (const DoseCommand& d : doses) s.out << "  -> " << describe(d) << '\n';
    if (dosesBothReefCodeParts(doses)) s.out << "Dose Reef Code A and B separately, at least 60 seconds apart.\n";
}

// ---------- guided entry ----------

bool promptYesNo(Session& s, const std::string& question) {
    const std::string answer = prompt(s, question + " (y/n): ");
    return !answer.empty() && (answer[0] == 'y' || answer[0] == 'Y');
}

std::string promptWithDefault(Session& s, const std::string& label, const std::string& fallback) {
    const std::string shown = fallback.empty() ? "" : " [" + fallback + "]";
    const std::string value = prompt(s, label + shown + ": ");
    return value.empty() ? fallback : value;
}

// Re-asks until the user types a number. nullopt only if input runs out.
std::optional<double> promptNumber(Session& s, Param p) {
    while (s.in) {
        std::optional<double> v = toNumber(prompt(s, "  " + nameOf(p) + ": "));
        if (v) return v;
        if (s.in) s.out << "  Enter a number.\n";
    }
    return std::nullopt;
}

// Date, time, and tank (Enter accepts the [default]). nullopt if date or time is malformed.
std::optional<Reading> promptKeys(Session& s, const std::string& date, const std::string& time) {
    Reading r;
    r.date = promptWithDefault(s, "Date (YYYY-MM-DD)", date);
    r.time = promptWithDefault(s, "Time (HH:MM)", time);
    r.tank = promptWithDefault(s, "Tank", s.tank);
    if (isValidDate(r.date) && isValidTime(r.time) && !r.tank.empty()) return r;
    s.out << "Invalid date or time.\n";
    return std::nullopt;
}

// Asks for every value of one water test. nullopt if anything is invalid or impossible.
std::optional<Reading> promptGuidedReading(Session& s, const std::string& date, const std::string& time) {
    std::optional<Reading> r = promptKeys(s, date, time);
    for (int i = 0; r && i < kParamCount; ++i) {
        std::optional<double> v = promptNumber(s, paramAt(i));
        if (v) setValue(*r, paramAt(i), *v); else r.reset();
    }
    if (r && isPlausible(*r)) return r;
    if (r) s.out << "Rejected: a value is physically impossible.\n";
    return std::nullopt;
}

// New tests are appended to the CSV, so the file keeps full history even after
// old days roll out of the circular array.
void appendToCsv(Session& s, const Reading& r) {
    if (!s.autosave) return;
    s.out << (appendToFile(s.dataPath, r) ? "Appended to " : "Could not write ") << s.dataPath << '\n';
}

void addGuided(Session& s, const std::string& date, const std::string& time);

// Stores the reading, prints Brightwell doses, and offers a same-day retest after dosing.
void storeAndDose(Session& s, const Reading& r) {
    const InsertResult result = s.log.insert(r);
    s.out << insertMessage(result);
    if (result != InsertResult::NewDay && result != InsertResult::Retest) return;
    appendToCsv(s, r);
    printDoses(s, r);
    if (!dosingFor(r, s.gallons).empty() && promptYesNo(s, "Log a retest now?")) addGuided(s, r.date, "");
}

void addGuided(Session& s, const std::string& date, const std::string& time) {
    std::optional<Reading> r = promptGuidedReading(s, date, time);
    if (r) storeAndDose(s, *r);
}

void printStatsLine(Session& s, Param p, const ParamStats& st) {
    s.out << std::left << std::setw(12) << nameOf(p) << std::right << std::fixed << std::setprecision(3)
          << "  min " << std::setw(9) << st.min << "  max " << std::setw(9) << st.max
          << "  avg " << std::setw(9) << st.avg << '\n';
    s.out.unsetf(std::ios::fixed);
}

// ---------- menu actions ----------

void showAll(Session& s) {
    s.out << formatTable(s.log.allReadings());
    s.out << s.log.dayCount() << " days, " << s.log.readingCount() << " readings.\n";
}

void findDay(Session& s) {
    std::optional<std::string> date = promptDate(s, "Date");
    if (!date) return;
    const DayChain* day = s.log.findDay(*date);
    s.out << (day ? formatTable(day->oldestFirst()) : "No test found for that date.\n");
}

void showRange(Session& s) {
    std::optional<std::string> from = promptDate(s, "Start date");
    std::optional<std::string> to = from ? promptDate(s, "End date") : std::nullopt;
    if (to) s.out << formatTable(s.log.latestInRange(*from, *to));
}

void addTest(Session& s) {
    s.out << "Enter the test values (press Enter to accept a [default]).\n";
    addGuided(s, s.today, "08:00");
}

// Edits and deletes change existing lines, so the whole CSV is rewritten from the log.
void rewriteCsv(Session& s) {
    if (!s.autosave) return;
    s.out << (saveToFile(s.dataPath, s.log) ? "Saved to " : "Could not write ") << s.dataPath << '\n';
}

void updateTest(Session& s) {
    std::optional<Reading> r = promptReading(s);
    if (!r) return;
    const bool updated = s.log.update(*r);
    s.out << (updated ? "Updated.\n" : "No test at that date and time. Use Add instead.\n");
    if (updated) rewriteCsv(s);
}

void deleteDay(Session& s) {
    std::optional<std::string> date = promptDate(s, "Date to delete");
    if (!date) return;
    const bool removed = s.log.removeDay(*date);
    s.out << (removed ? "Deleted.\n" : "No test found for that date.\n");
    if (removed) rewriteCsv(s);
}

void showStats(Session& s) {
    std::optional<std::string> from = promptDate(s, "Start date");
    std::optional<std::string> to = from ? promptDate(s, "End date") : std::nullopt;
    if (!to) return;
    std::vector<Reading> rows = s.log.latestInRange(*from, *to);
    if (rows.empty()) s.out << "No data in that range.\n";
    for (int i = 0; !rows.empty() && i < kParamCount; ++i)
        printStatsLine(s, paramAt(i), *computeStats(rows, paramAt(i)));
}

void showAlerts(Session& s) {
    std::vector<Alert> alerts = findAlerts(s.log.allReadings());
    std::vector<Swing> swings = findAlkSwings(s.log.latestPerDay());
    for (const Alert& a : alerts) s.out << describe(a) << '\n';
    for (const Swing& w : swings) s.out << describe(w) << '\n';
    if (alerts.empty() && swings.empty()) s.out << "All readings in range.\n";
}

void save(Session& s) {
    std::string path = prompt(s, "Save to [" + s.dataPath + "]: ");
    if (path.empty()) path = s.dataPath;
    s.out << (saveToFile(path, s.log) ? "Saved to " + path + "\n" : "Could not write " + path + "\n");
}

const std::map<std::string, Action> kActions = {
    {"1", showAll},
    {"2", findDay},
    {"3", showRange},
    {"4", addTest},
    {"5", updateTest},
    {"6", deleteDay},
    {"7", showStats},
    {"8", showAlerts},
    {"9", save},
};

void printMenu(Session& s) {
    s.out << "\n=== Reef Tank Log ===\n"
          << "1) Show all tests     2) Find a day        3) Date range\n"
          << "4) Add test/retest    5) Update a test     6) Delete a day\n"
          << "7) Statistics         8) Alerts            9) Save\n"
          << "0) Quit\n";
}
}  // namespace

void runMenu(Session& s) {
    while (s.in) {
        printMenu(s);
        const std::string choice = prompt(s, "> ");
        if (choice == "0" || !s.in) return;
        auto action = kActions.find(choice);
        if (action == kActions.end()) s.out << "Unknown option.\n";
        else action->second(s);
    }
}

void offerTodaysTest(Session& s) {
    if (!isValidDate(s.today) || s.log.findDay(s.today)) return;
    if (promptYesNo(s, "No test logged for today (" + s.today + "). Add today's 08:00 test now?"))
        addGuided(s, s.today, "08:00");
}