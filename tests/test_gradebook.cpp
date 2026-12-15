#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>

#include "core.hpp"
#include "sqlite3.h"
#include "storage.hpp"

namespace {
int checks = 0;
void require(bool result, const char* message) {
  ++checks;
  if (!result)
    throw std::runtime_error(message);
}
void sql(const std::string& path, const char* query) {
  sqlite3* db = nullptr;
  require(sqlite3_open(path.c_str(), &db) == SQLITE_OK, "open fixture database");
  int result = sqlite3_exec(db, query, nullptr, nullptr, nullptr);
  sqlite3_close(db);
  require(result == SQLITE_OK, "execute fixture SQL");
}
struct TemporaryDirectory {
  std::filesystem::path path =
      std::filesystem::temp_directory_path() /
      ("gradebook-test-" +
       std::to_string(std::chrono::high_resolution_clock::now().time_since_epoch().count()));
  TemporaryDirectory() {
    std::filesystem::create_directories(path);
  }
  ~TemporaryDirectory() {
    std::error_code ec;
    std::filesystem::remove_all(path, ec);
  }
};
}  // namespace

int main() {
  try {
    int number = 42;
    require(parse_int("-12", number) && number == -12, "negative integer");
    require(!parse_int("12x", number), "reject trailing junk");
    require(!parse_int("99999999999999999999", number), "reject overflow");
    double real = 42;
    require(!parse_double("nan", real) && real == 42, "reject NaN without modifying output");
    require(!parse_double("inf", real), "reject infinity");
    require(parse_double("3.75", real) && real == 3.75, "parse decimal");
    require(parse_double("4,25", real) && real == 4.25, "Russian decimal separator");
    require(!parse_double("4,2.5", real) && real == 4.25, "reject mixed separators");
    require(!parse_double("0x1p2", real), "reject hexadecimal average");
    require(trim(" \t Анна \r\n") == "Анна", "trim whitespace");
    require(fold_search_case("АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ ABC") ==
                "абвгдеёжзийклмнопрстуфхцчшщъыьэюя abc",
            "Russian and ASCII case folding");
    require(utf8_truncate("Привет", 3) == "При", "UTF-8 truncation");
    require(pad_right_utf8("ФИО", 5) == "ФИО  ", "UTF-8 padding");
    require(csv_escape("А;\"Б\"\nВ", ';') == "\"А;\"\"Б\"\"\nВ\"", "CSV quoting");
    require(csv_escape("=1+1", ';') == "'=1+1", "CSV formula prefix");
    require(csv_escape("  @SUM(A1)", ';') == "'  @SUM(A1)", "CSV leading whitespace");
    require(csv_escape("\t=1+1", ';') == "'\t=1+1", "CSV tab prefix");

    auto data = demo_data();
    require(std::abs(average_subjects_for_student(data, 1) - 25.0 / 6.0) < 1e-10,
            "equal weight per subject, including all attempts");
    require(average_subjects_for_student(data, 4) == -1, "missing grades sentinel");
    require(format_avg(-1) == "нет", "missing average display");
    require(next_attempt(data, 1, 1) == 3, "next attempt");
    data.grades[0].id = 100;  // ID order differs from attempt order.
    require(subject_aggregates_for_student(data, 1).at(1).latest_value == 5,
            "latest is by attempt, not ID");
    require(grades_for_student_subject(data, 1, 1) == std::vector<int>({2, 5}), "attempt ordering");
    require(filter_students(data, 1, "СМИРНОВА", false, 0).size() == 1,
            "Russian search with group filter");
    require(filter_students(data, -1, "", false, 0).size() == 1, "ungrouped filter");
    require(filter_students(data, 0, "", true, 4).size() == 2,
            "minimum average excludes ungraded students");

    TemporaryDirectory dir;
    const auto path = (dir.path / "roundtrip.db").u8string();
    require(save_data(data, path), "save demo");
    DataStore restored;
    require(load_data(restored, path), "load demo");
    require(restored.students.size() == 4 && restored.students[0].name == "Анна Смирнова",
            "UTF-8 roundtrip");
    require(restored.students[3].group_id == 0 && restored.grades.size() == 9,
            "NULL group and grades roundtrip");
    require(restored.next_grade_id == 101 && restored.next_student_id == 5,
            "IDs restored from maximum");
    auto invalid = data;
    invalid.grades[0].value = 6;
    require(!save_data(invalid, path), "reject invalid grade");
    invalid = data;
    invalid.grades[0].student_id = 999;
    require(!save_data(invalid, path), "reject orphan grade");
    invalid = data;
    invalid.grades[0].attempt = 2;
    require(!save_data(invalid, path), "reject duplicate attempt");
    invalid = data;
    invalid.students[0].name = "  ";
    require(!save_data(invalid, path), "reject blank name");

    sql(path,
        "CREATE TRIGGER reject_grade BEFORE INSERT ON grades BEGIN SELECT RAISE(ABORT,'test "
        "failure'); END;");
    auto changed = data;
    changed.groups[0].name = "Changed";
    require(!save_data(changed, path), "insertion failure after DELETE");
    require(load_data(restored, path) && restored.groups[0].name == "ИС-21" &&
                restored.grades.size() == 9,
            "transaction rollback preserves full original database");
    sql(path,
        "DROP TRIGGER reject_grade; ALTER TABLE grades RENAME COLUMN attempt TO broken_attempt;");
    require(!load_data(restored, path), "query preparation failure is not an empty success");
    require(restored.students.size() == 4 && restored.grades.size() == 9,
            "failed load leaves destination unchanged");
    const auto corrupt = (dir.path / "corrupt.db").u8string();
    std::ofstream(corrupt) << "not a database";
    require(!load_data(restored, corrupt), "reject corrupted database");

    const auto legacy = (dir.path / "legacy.db").u8string();
    sql(legacy,
        "CREATE TABLE groups(id INTEGER PRIMARY KEY,name TEXT NOT NULL);"
        "CREATE TABLE students(id INTEGER PRIMARY KEY,name TEXT NOT NULL,group_id INTEGER);"
        "CREATE TABLE subjects(id INTEGER PRIMARY KEY,name TEXT NOT NULL);"
        "CREATE TABLE grades(id INTEGER PRIMARY KEY,student_id INTEGER,subject_id INTEGER,value "
        "INTEGER,attempt INTEGER);");
    require(save_data(data, legacy) && load_data(restored, legacy),
            "v1.0 schema remains readable and writable");
    sql(legacy, "UPDATE grades SET student_id=999 WHERE id=100;");
    require(!load_data(restored, legacy), "do not silently discard invalid legacy rows");
    std::cout << checks << " checks passed\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << "FAIL: " << error.what() << '\n';
    return 1;
  }
}
