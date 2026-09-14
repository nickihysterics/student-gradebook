#include "storage.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <set>
#include <stdexcept>
#include <tuple>

#include "core.hpp"
#include "sqlite3.h"

std::string kDataDir = "data";
std::string kExportDir = "exports";

namespace {
using Database = std::unique_ptr<sqlite3, decltype(&sqlite3_close)>;
using Statement = std::unique_ptr<sqlite3_stmt, decltype(&sqlite3_finalize)>;

void check(int result, sqlite3* db) {
  if (result != SQLITE_OK)
    throw std::runtime_error(sqlite3_errmsg(db));
}

void execute(sqlite3* db, const char* sql) {
  check(sqlite3_exec(db, sql, nullptr, nullptr, nullptr), db);
}

Database open_database(const std::string& path) {
  sqlite3* raw = nullptr;
  int result = sqlite3_open(path.c_str(), &raw);
  Database db(raw, sqlite3_close);
  if (result != SQLITE_OK) {
    throw std::runtime_error(raw ? sqlite3_errmsg(raw) : "Cannot open SQLite database");
  }
  check(sqlite3_busy_timeout(db.get(), 3000), db.get());
  execute(db.get(), "PRAGMA foreign_keys = ON;");
  return db;
}

void init_db(sqlite3* db) {
  execute(
      db,
      "CREATE TABLE IF NOT EXISTS groups ("
      "id INTEGER PRIMARY KEY CHECK(id > 0), name TEXT NOT NULL CHECK(length(trim(name)) > 0));"
      "CREATE TABLE IF NOT EXISTS students ("
      "id INTEGER PRIMARY KEY CHECK(id > 0), name TEXT NOT NULL CHECK(length(trim(name)) > 0),"
      "group_id INTEGER REFERENCES groups(id));"
      "CREATE TABLE IF NOT EXISTS subjects ("
      "id INTEGER PRIMARY KEY CHECK(id > 0), name TEXT NOT NULL CHECK(length(trim(name)) > 0));"
      "CREATE TABLE IF NOT EXISTS grades ("
      "id INTEGER PRIMARY KEY CHECK(id > 0), student_id INTEGER NOT NULL REFERENCES students(id),"
      "subject_id INTEGER NOT NULL REFERENCES subjects(id), value INTEGER NOT NULL CHECK(value "
      "BETWEEN 1 AND 5),"
      "attempt INTEGER NOT NULL CHECK(attempt > 0), UNIQUE(student_id, subject_id, attempt));");
}

Statement prepare(sqlite3* db, const char* sql) {
  sqlite3_stmt* raw = nullptr;
  int result = sqlite3_prepare_v2(db, sql, -1, &raw, nullptr);
  Statement stmt(raw, sqlite3_finalize);
  check(result, db);
  return stmt;
}

void bind(sqlite3_stmt* stmt, int index, int value) {
  check(sqlite3_bind_int(stmt, index, value), sqlite3_db_handle(stmt));
}

void bind(sqlite3_stmt* stmt, int index, const std::string& value) {
  check(sqlite3_bind_text(stmt, index, value.c_str(), -1, SQLITE_TRANSIENT),
        sqlite3_db_handle(stmt));
}

void insert(sqlite3_stmt* stmt) {
  if (sqlite3_step(stmt) != SQLITE_DONE)
    throw std::runtime_error(sqlite3_errmsg(sqlite3_db_handle(stmt)));
  check(sqlite3_reset(stmt), sqlite3_db_handle(stmt));
  check(sqlite3_clear_bindings(stmt), sqlite3_db_handle(stmt));
}

std::string column_text(sqlite3_stmt* stmt, int col) {
  const auto* value = sqlite3_column_text(stmt, col);
  if (!value)
    throw std::runtime_error("NULL name in database");
  return {reinterpret_cast<const char*>(value),
          static_cast<size_t>(sqlite3_column_bytes(stmt, col))};
}

int column_int(sqlite3_stmt* stmt, int col) {
  auto value = sqlite3_column_int64(stmt, col);
  if (sqlite3_column_type(stmt, col) != SQLITE_INTEGER || value < 0 ||
      value >= std::numeric_limits<int>::max()) {
    throw std::runtime_error("Invalid integer in database");
  }
  return static_cast<int>(value);
}

template <class Callback>
void query(sqlite3* db, const char* sql, Callback callback) {
  auto stmt = prepare(db, sql);
  int result;
  while ((result = sqlite3_step(stmt.get())) == SQLITE_ROW)
    callback(stmt.get());
  if (result != SQLITE_DONE)
    throw std::runtime_error(sqlite3_errmsg(db));
}

template <class T>
void validate_records(const std::vector<T>& records) {
  std::set<int> ids;
  for (const auto& item : records) {
    if (item.id <= 0 || item.id >= std::numeric_limits<int>::max() || !ids.insert(item.id).second ||
        trim(item.name).empty() || item.name.find('\0') != std::string::npos) {
      throw std::runtime_error("Invalid or duplicate record");
    }
  }
}

void validate(const DataStore& data) {
  validate_records(data.groups);
  validate_records(data.students);
  validate_records(data.subjects);
  for (const auto& student : data.students) {
    if (student.group_id != 0 && !find_group(data, student.group_id))
      throw std::runtime_error("Student references a missing group");
  }
  std::set<int> ids;
  std::set<std::tuple<int, int, int>> attempts;
  for (const auto& grade : data.grades) {
    if (grade.id <= 0 || grade.id >= std::numeric_limits<int>::max() ||
        !ids.insert(grade.id).second || grade.value < kMinGrade || grade.value > kMaxGrade ||
        grade.attempt <= 0 || grade.attempt >= std::numeric_limits<int>::max() ||
        !find_student(data, grade.student_id) || !find_subject(data, grade.subject_id) ||
        !attempts.emplace(grade.student_id, grade.subject_id, grade.attempt).second)
      throw std::runtime_error("Invalid grade or duplicate attempt");
  }
}
}  // namespace

std::string db_path() {
  return (std::filesystem::u8path(kDataDir) / "data_store.db").u8string();
}
std::string export_path(const std::string& name) {
  return (std::filesystem::u8path(kExportDir) / name).u8string();
}
void ensure_storage_dirs() {
  std::filesystem::create_directories(std::filesystem::u8path(kDataDir));
}

bool save_data(const DataStore& data, const std::string& path) {
  try {
    validate(data);
    auto db = open_database(path);
    execute(db.get(), "BEGIN IMMEDIATE;");
    // On any exception SQLite rolls the uncommitted transaction back when RAII closes the
    // connection.
    init_db(db.get());
    execute(db.get(),
            "DELETE FROM grades; DELETE FROM students; DELETE FROM subjects; DELETE FROM groups;");
    auto groups = prepare(db.get(), "INSERT INTO groups(id,name) VALUES(?,?);");
    for (const auto& item : data.groups) {
      bind(groups.get(), 1, item.id);
      bind(groups.get(), 2, item.name);
      insert(groups.get());
    }
    auto students = prepare(db.get(), "INSERT INTO students(id,name,group_id) VALUES(?,?,?);");
    for (const auto& item : data.students) {
      bind(students.get(), 1, item.id);
      bind(students.get(), 2, item.name);
      if (item.group_id)
        bind(students.get(), 3, item.group_id);
      else
        check(sqlite3_bind_null(students.get(), 3), db.get());
      insert(students.get());
    }
    auto subjects = prepare(db.get(), "INSERT INTO subjects(id,name) VALUES(?,?);");
    for (const auto& item : data.subjects) {
      bind(subjects.get(), 1, item.id);
      bind(subjects.get(), 2, item.name);
      insert(subjects.get());
    }
    auto grades = prepare(
        db.get(), "INSERT INTO grades(id,student_id,subject_id,value,attempt) VALUES(?,?,?,?,?);");
    for (const auto& item : data.grades) {
      bind(grades.get(), 1, item.id);
      bind(grades.get(), 2, item.student_id);
      bind(grades.get(), 3, item.subject_id);
      bind(grades.get(), 4, item.value);
      bind(grades.get(), 5, item.attempt);
      insert(grades.get());
    }
    execute(db.get(), "COMMIT;");
    return true;
  } catch (const std::exception& error) {
    std::cerr << "Ошибка сохранения SQLite: " << error.what() << '\n';
    return false;
  }
}

bool load_data(DataStore& data, const std::string& path) {
  try {
    auto db = open_database(path);
    execute(db.get(), "BEGIN;");
    std::set<std::string> tables;
    query(db.get(),
          "SELECT name FROM sqlite_master WHERE type='table' AND name NOT LIKE 'sqlite_%';",
          [&](sqlite3_stmt* stmt) { tables.insert(column_text(stmt, 0)); });
    if (tables.empty())
      init_db(db.get());
    else if (tables != std::set<std::string>{"groups", "students", "subjects", "grades"})
      throw std::runtime_error("Incomplete or unsupported database schema");
    DataStore temp;
    query(db.get(), "SELECT id,name FROM groups ORDER BY id;",
          [&](sqlite3_stmt* s) { temp.groups.push_back({column_int(s, 0), column_text(s, 1)}); });
    query(db.get(), "SELECT id,name,group_id FROM students ORDER BY id;", [&](sqlite3_stmt* s) {
      temp.students.push_back({column_int(s, 0), column_text(s, 1),
                               sqlite3_column_type(s, 2) == SQLITE_NULL ? 0 : column_int(s, 2)});
    });
    query(db.get(), "SELECT id,name FROM subjects ORDER BY id;",
          [&](sqlite3_stmt* s) { temp.subjects.push_back({column_int(s, 0), column_text(s, 1)}); });
    query(db.get(), "SELECT id,student_id,subject_id,value,attempt FROM grades ORDER BY id;",
          [&](sqlite3_stmt* s) {
            temp.grades.push_back({column_int(s, 0), column_int(s, 1), column_int(s, 2),
                                   column_int(s, 3), column_int(s, 4)});
          });
    validate(temp);
    auto next = [](const auto& records) {
      int result = 1;
      for (const auto& item : records)
        result = std::max(result, item.id + 1);
      return result;
    };
    temp.next_group_id = next(temp.groups);
    temp.next_student_id = next(temp.students);
    temp.next_subject_id = next(temp.subjects);
    temp.next_grade_id = next(temp.grades);
    execute(db.get(), "COMMIT;");
    data = std::move(temp);
    return true;
  } catch (const std::exception& error) {
    std::cerr << "Ошибка загрузки SQLite: " << error.what() << '\n';
    return false;
  }
}

void autosave_or_throw(const DataStore& data) {
  if (!save_data(data, db_path())) {
    throw std::runtime_error(
        "Изменение не сохранено. Работа остановлена; предыдущие данные остались в базе.");
  }
}

DataStore demo_data() {
  DataStore data;
  data.groups = {{1, "ИС-21"}, {2, "ПИ-22"}};
  data.students = {{1, "Анна Смирнова", 1},
                   {2, "Иван Петров", 1},
                   {3, "Мария Орлова", 2},
                   {4, "Алексей Соколов", 0}};
  data.subjects = {{1, "Программирование"}, {2, "Математика"}, {3, "Базы данных"}};
  data.grades = {{1, 1, 1, 2, 1}, {2, 1, 1, 5, 2}, {3, 1, 2, 4, 1},
                 {4, 1, 3, 5, 1}, {5, 2, 1, 2, 1}, {6, 2, 2, 3, 1},
                 {7, 3, 1, 5, 1}, {8, 3, 2, 5, 1}, {9, 3, 3, 4, 1}};
  data.next_group_id = 3;
  data.next_student_id = 5;
  data.next_subject_id = 4;
  data.next_grade_id = 10;
  return data;
}

std::string csv_escape(const std::string& input, char delim) {
  std::string text = input;
  auto first = text.find_first_not_of(" ");
  if (first != std::string::npos &&
      std::string("=+-@\t\r\n").find(text[first]) != std::string::npos) {
    text.insert(text.begin(), '\'');
  }
  bool needs_quotes = false;
  for (char c : text) {
    if (c == delim || c == '"' || c == '\n' || c == '\r') {
      needs_quotes = true;
      break;
    }
  }
  if (!needs_quotes) {
    return text;
  }
  std::string out;
  out.reserve(text.size() + 2);
  out.push_back('"');
  for (char c : text) {
    if (c == '"') {
      out.push_back('"');
      out.push_back('"');
    } else {
      out.push_back(c);
    }
  }
  out.push_back('"');
  return out;
}

void export_csv(const DataStore& data) {
  std::filesystem::create_directories(std::filesystem::u8path(kExportDir));
  std::ofstream groups_file(std::filesystem::u8path(export_path("export_groups.csv")),
                            std::ios::binary);
  std::ofstream students_file(std::filesystem::u8path(export_path("export_students.csv")),
                              std::ios::binary);
  std::ofstream subjects_file(std::filesystem::u8path(export_path("export_subjects.csv")),
                              std::ios::binary);
  std::ofstream grades_file(std::filesystem::u8path(export_path("export_grades.csv")),
                            std::ios::binary);
  if (!groups_file || !students_file || !subjects_file || !grades_file) {
    throw std::runtime_error("Не удалось открыть файлы для экспорта.");
  }

  auto write_utf8_bom = [](std::ofstream& out) {
    const unsigned char bom[] = {0xEF, 0xBB, 0xBF};
    out.write(reinterpret_cast<const char*>(bom), sizeof(bom));
  };
  write_utf8_bom(groups_file);
  write_utf8_bom(students_file);
  write_utf8_bom(subjects_file);
  write_utf8_bom(grades_file);

  groups_file << "ID_группы" << kCsvDelim << "Название_группы\n";
  for (const auto& group : data.groups) {
    groups_file << group.id << kCsvDelim << csv_escape(group.name, kCsvDelim) << "\n";
  }

  // Используем точку с запятой - привычный разделитель для Excel в RU локали.
  students_file << "ID_студента" << kCsvDelim << "Имя_студента" << kCsvDelim << "ID_группы"
                << kCsvDelim << "Группа\n";
  for (const auto& student : data.students) {
    students_file << student.id << kCsvDelim << csv_escape(student.name, kCsvDelim) << kCsvDelim
                  << student.group_id << kCsvDelim
                  << csv_escape(group_name_or_none(data, student.group_id), kCsvDelim) << "\n";
  }

  subjects_file << "ID_предмета" << kCsvDelim << "Название_предмета\n";
  for (const auto& subject : data.subjects) {
    subjects_file << subject.id << kCsvDelim << csv_escape(subject.name, kCsvDelim) << "\n";
  }

  grades_file << "ID_оценки" << kCsvDelim << "ID_студента" << kCsvDelim << "ID_предмета"
              << kCsvDelim << "Попытка" << kCsvDelim << "Оценка\n";
  for (const auto& grade : data.grades) {
    grades_file << grade.id << kCsvDelim << grade.student_id << kCsvDelim << grade.subject_id
                << kCsvDelim << grade.attempt << kCsvDelim << grade.value << "\n";
  }

  groups_file.close();
  students_file.close();
  subjects_file.close();
  grades_file.close();
  if (!groups_file || !students_file || !subjects_file || !grades_file)
    throw std::runtime_error("Ошибка записи CSV. Экспорт не завершён.");
  std::cout << "Экспортировано в папку '" << kExportDir
            << "': "
               "export_groups.csv, export_students.csv, "
               "export_subjects.csv, export_grades.csv\n";
}
