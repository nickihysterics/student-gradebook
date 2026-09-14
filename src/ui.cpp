#include "ui.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

#include "core.hpp"
#include "storage.hpp"

std::string read_line(const std::string& prompt, bool allow_empty) {
  while (true) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) {
      std::cout << "\nВвод закрыт.\n";
      throw InputClosed{};
    }
    if (allow_empty || !trim(line).empty()) {
      return line;
    }
    std::cout << "Поле не может быть пустым.\n";
  }
}

int read_int(const std::string& prompt, int min_value, int max_value) {
  while (true) {
    std::string line = trim(read_line(prompt, true));
    if (line.empty()) {
      std::cout << "Введите число.\n";
      continue;
    }
    int value = 0;
    if (!parse_int(line, value)) {
      std::cout << "Введите корректное целое число.\n";
      continue;
    }
    if (value < min_value || value > max_value) {
      std::cout << "Значение должно быть между " << min_value << " и " << max_value << ".\n";
      continue;
    }
    return value;
  }
}

bool read_int_optional(const std::string& prompt, int min_value, int max_value, int& out) {
  while (true) {
    std::string line = trim(read_line(prompt, true));
    if (line.empty()) {
      return false;
    }
    int value = 0;
    if (!parse_int(line, value)) {
      std::cout << "Введите корректное целое число.\n";
      continue;
    }
    if (value < min_value || value > max_value) {
      std::cout << "Значение должно быть между " << min_value << " и " << max_value << ".\n";
      continue;
    }
    out = value;
    return true;
  }
}

bool read_double_optional(const std::string& prompt, double min_value, double max_value,
                          double& out) {
  while (true) {
    std::string line = trim(read_line(prompt, true));
    if (line.empty()) {
      return false;
    }
    double value = 0.0;
    if (!parse_double(line, value)) {
      std::cout << "Введите корректное число.\n";
      continue;
    }
    if (value < min_value || value > max_value) {
      std::cout << "Значение должно быть между " << min_value << " и " << max_value << ".\n";
      continue;
    }
    out = value;
    return true;
  }
}

void print_table_row(const std::vector<std::string>& cols, const std::vector<int>& widths,
                     const std::vector<bool>& align_right) {
  for (size_t i = 0; i < widths.size(); ++i) {
    size_t width = widths[i] < 1 ? 1 : static_cast<size_t>(widths[i]);
    std::string cell = (i < cols.size()) ? fit_cell(cols[i], width) : std::string();
    bool right = i < align_right.size() && align_right[i];
    cell = right ? pad_left_utf8(cell, width) : pad_right_utf8(cell, width);
    std::cout << "| " << cell << " ";
  }
  std::cout << "|\n";
}

void print_table_row(const std::vector<std::string>& cols, const std::vector<int>& widths) {
  print_table_row(cols, widths, {});
}

void print_table_line(const std::vector<int>& widths) {
  for (size_t i = 0; i < widths.size(); ++i) {
    size_t width = widths[i] < 1 ? 1 : static_cast<size_t>(widths[i]);
    std::cout << "+" << std::string(width + 2, '-');
  }
  std::cout << "+\n";
}

int read_group_id_allow_none(const DataStore& data, const std::string& prompt) {
  while (true) {
    int id = read_int(prompt, 0, std::numeric_limits<int>::max());
    if (id == 0) {
      return 0;
    }
    if (find_group(data, id)) {
      return id;
    }
    std::cout << "Группа не найдена.\n";
  }
}

bool read_group_id_optional(const DataStore& data, const std::string& prompt, int& out) {
  while (true) {
    std::string line = trim(read_line(prompt, true));
    if (line.empty()) {
      return false;
    }
    int value = 0;
    if (!parse_int(line, value)) {
      std::cout << "Введите корректное целое число.\n";
      continue;
    }
    if (value < 0) {
      std::cout << "Значение должно быть 0 или больше.\n";
      continue;
    }
    if (value != 0 && !find_group(data, value)) {
      std::cout << "Группа не найдена.\n";
      continue;
    }
    out = value;
    return true;
  }
}

int read_student_id_or_cancel(const DataStore& data, const std::string& prompt) {
  while (true) {
    int id = read_int(prompt, 0, std::numeric_limits<int>::max());
    if (id == 0) {
      return 0;
    }
    if (find_student(data, id)) {
      return id;
    }
    std::cout << "Студент не найден.\n";
  }
}

int read_subject_id_or_cancel(const DataStore& data, const std::string& prompt) {
  while (true) {
    int id = read_int(prompt, 0, std::numeric_limits<int>::max());
    if (id == 0) {
      return 0;
    }
    if (find_subject(data, id)) {
      return id;
    }
    std::cout << "Предмет не найден.\n";
  }
}

int read_group_filter(const DataStore& data, const std::string& prompt) {
  while (true) {
    int id = read_int(prompt, -1, std::numeric_limits<int>::max());
    if (id <= 0) {
      return id;
    }
    if (find_group(data, id)) {
      return id;
    }
    std::cout << "Группа не найдена.\n";
  }
}

void print_students_simple(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  std::cout << "Студенты:\n";
  const std::vector<int> widths = {4, 28, 20};
  const std::vector<bool> align_right = {true, false, false};
  print_table_line(widths);
  print_table_row({"ID", "ФИО", "Группа"}, widths, align_right);
  print_table_line(widths);
  for (const auto& student : data.students) {
    print_table_row(
        {std::to_string(student.id), student.name, group_name_or_none(data, student.group_id)},
        widths, align_right);
  }
  print_table_line(widths);
}

void print_groups_simple(const DataStore& data) {
  if (data.groups.empty()) {
    std::cout << "Нет групп.\n";
    return;
  }
  std::cout << "Группы:\n";
  const std::vector<int> widths = {4, 28};
  const std::vector<bool> align_right = {true, false};
  print_table_line(widths);
  print_table_row({"ID", "Название"}, widths, align_right);
  print_table_line(widths);
  for (const auto& group : data.groups) {
    print_table_row({std::to_string(group.id), group.name}, widths, align_right);
  }
  print_table_line(widths);
}

void print_subjects_simple(const DataStore& data) {
  if (data.subjects.empty()) {
    std::cout << "Нет предметов.\n";
    return;
  }
  std::cout << "Предметы:\n";
  const std::vector<int> widths = {4, 28};
  const std::vector<bool> align_right = {true, false};
  print_table_line(widths);
  print_table_row({"ID", "Название"}, widths, align_right);
  print_table_line(widths);
  for (const auto& subject : data.subjects) {
    print_table_row({std::to_string(subject.id), subject.name}, widths, align_right);
  }
  print_table_line(widths);
}

void print_grades_simple(const DataStore& data) {
  if (data.grades.empty()) {
    std::cout << "Нет оценок.\n";
    return;
  }
  std::cout << "Оценки:\n";
  const std::vector<int> widths = {4, 24, 24, 8, 8};
  const std::vector<bool> align_right = {true, false, false, true, true};
  print_table_line(widths);
  print_table_row({"ID", "Студент", "Предмет", "Попытка", "Оценка"}, widths, align_right);
  print_table_line(widths);
  for (const auto& grade : data.grades) {
    print_table_row({std::to_string(grade.id), student_name_or_unknown(data, grade.student_id),
                     subject_name_or_unknown(data, grade.subject_id), std::to_string(grade.attempt),
                     std::to_string(grade.value)},
                    widths, align_right);
  }
  print_table_line(widths);
}

void list_students_detailed(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  std::cout << "Список студентов:\n";
  const std::vector<int> widths = {4, 28, 20, 12};
  const std::vector<bool> align_right = {true, false, false, true};
  print_table_line(widths);
  print_table_row({"ID", "ФИО", "Группа", "Ср.балл"}, widths, align_right);
  print_table_line(widths);
  for (const auto& student : data.students) {
    auto aggregates = subject_aggregates_for_student(data, student.id);
    double avg = -1.0;
    if (!aggregates.empty()) {
      double sum = 0.0;
      int count = 0;
      for (const auto& entry : aggregates) {
        const SubjectAggregate& agg = entry.second;
        if (agg.count > 0) {
          sum += static_cast<double>(agg.sum) / static_cast<double>(agg.count);
          ++count;
        }
      }
      if (count > 0) {
        avg = sum / static_cast<double>(count);
      }
    }
    print_table_row({std::to_string(student.id), student.name,
                     group_name_or_none(data, student.group_id), format_avg(avg)},
                    widths, align_right);

    if (aggregates.empty()) {
      std::cout << "  Предметы: нет\n";
      continue;
    }
    std::cout << "  Предметы:\n";
    const std::vector<int> subj_widths = {4, 26, 10, 10, 30};
    const std::vector<bool> subj_align = {true, false, true, true, false};
    print_table_line(subj_widths);
    print_table_row({"ID", "Предмет", "Ср.балл", "Последн.", "Оценки"}, subj_widths, subj_align);
    print_table_line(subj_widths);
    for (const auto& entry : aggregates) {
      const SubjectAggregate& agg = entry.second;
      double subj_avg =
          (agg.count == 0) ? -1.0 : static_cast<double>(agg.sum) / static_cast<double>(agg.count);
      std::vector<Grade> subject_grades;
      subject_grades.reserve(static_cast<size_t>(agg.count));
      for (const auto& grade : data.grades) {
        if (grade.student_id == student.id && grade.subject_id == entry.first) {
          subject_grades.push_back(grade);
        }
      }
      std::sort(subject_grades.begin(), subject_grades.end(),
                [](const Grade& a, const Grade& b) { return a.attempt < b.attempt; });
      std::vector<int> values;
      values.reserve(subject_grades.size());
      for (const auto& grade : subject_grades) {
        values.push_back(grade.value);
      }
      print_table_row({std::to_string(entry.first), subject_name_or_unknown(data, entry.first),
                       format_avg(subj_avg), std::to_string(agg.latest_value), join_grades(values)},
                      subj_widths, subj_align);
    }
    print_table_line(subj_widths);
  }
  print_table_line(widths);
}

void print_student_results(const DataStore& data, const std::vector<StudentResult>& results) {
  if (results.empty()) {
    std::cout << "Нет подходящих студентов.\n";
    return;
  }
  std::cout << "Результаты (" << results.size() << "):\n";
  const std::vector<int> widths = {4, 28, 20, 12};
  const std::vector<bool> align_right = {true, false, false, true};
  print_table_line(widths);
  print_table_row({"ID", "ФИО", "Группа", "Ср.балл"}, widths, align_right);
  print_table_line(widths);
  for (const auto& item : results) {
    const Student* student = item.student;
    print_table_row({std::to_string(student->id), student->name,
                     group_name_or_none(data, student->group_id), format_avg(item.avg)},
                    widths, align_right);
  }
  print_table_line(widths);
}

int read_group_for_new_student(DataStore& data) {
  if (data.groups.empty()) {
    int create_group_choice = read_int("Группы отсутствуют. Создать новую? 1-да, 0-нет: ", 0, 1);
    if (create_group_choice == 1) {
      std::string group_name = trim(read_line("Название новой группы: "));
      int group_id = create_group_record(data, group_name);
      std::cout << "Создана группа с ID " << group_id << ".\n";
      return group_id;
    }
    return 0;
  }

  print_groups_simple(data);
  while (true) {
    int group_id = read_int("ID группы (0 - без группы, -1 - создать новую): ", -1,
                            std::numeric_limits<int>::max());
    if (group_id == 0) {
      return 0;
    }
    if (group_id == -1) {
      std::string group_name = trim(read_line("Название новой группы: "));
      int new_group_id = create_group_record(data, group_name);
      std::cout << "Создана группа с ID " << new_group_id << ".\n";
      return new_group_id;
    }
    if (find_group(data, group_id)) {
      return group_id;
    }
    std::cout << "Группа не найдена.\n";
  }
}

void students_search_menu(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  if (!data.groups.empty()) {
    print_groups_simple(data);
  }
  int group_filter = read_group_filter(data, "ID группы (0 - все, -1 - без группы): ");
  std::string name_query = read_line("ФИО (часть, пусто - без фильтра): ", true);
  double min_avg = 0.0;
  bool use_min_avg = read_double_optional("Мин. средний балл (пусто - без фильтра): ", 0.0,
                                          static_cast<double>(kMaxGrade), min_avg);

  int sort_key = read_int("Сортировка: 1) ID 2) ФИО 3) Средний балл: ", 1, 3);
  int sort_order = read_int("Порядок: 1) Возрастание 2) Убывание: ", 1, 2);
  bool asc = (sort_order == 1);

  std::vector<StudentResult> results =
      filter_students(data, group_filter, name_query, use_min_avg, min_avg);

  auto cmp_asc = [sort_key](const StudentResult& a, const StudentResult& b) {
    if (sort_key == 1) {
      return a.student->id < b.student->id;
    }
    if (sort_key == 2) {
      std::string a_name = fold_search_case(a.student->name);
      std::string b_name = fold_search_case(b.student->name);
      if (a_name != b_name) {
        return a_name < b_name;
      }
      return a.student->id < b.student->id;
    }
    if (a.avg != b.avg) {
      return a.avg < b.avg;
    }
    return a.student->id < b.student->id;
  };

  std::sort(results.begin(), results.end(), [&](const StudentResult& a, const StudentResult& b) {
    return asc ? cmp_asc(a, b) : cmp_asc(b, a);
  });

  print_student_results(data, results);
}

void add_student(DataStore& data) {
  std::string name = trim(read_line("Имя студента: "));
  int group_id = read_group_for_new_student(data);
  int student_id = create_student_record(data, name, group_id);
  std::cout << "Добавлен студент с ID " << student_id << ".\n";
  autosave_or_throw(data);
}

void add_student_to_group(DataStore& data) {
  if (data.groups.empty()) {
    std::cout << "Сначала добавьте группы.\n";
    return;
  }
  print_groups_simple(data);
  while (true) {
    int group_id =
        read_int("ID группы для добавления студента: ", 1, std::numeric_limits<int>::max());
    if (!find_group(data, group_id)) {
      std::cout << "Группа не найдена.\n";
      continue;
    }
    std::string name = trim(read_line("Имя студента: "));
    int student_id = create_student_record(data, name, group_id);
    std::cout << "Добавлен студент с ID " << student_id << ".\n";
    autosave_or_throw(data);
    return;
  }
}

void edit_student(DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов для редактирования.\n";
    return;
  }
  print_students_simple(data);
  int id = read_int("ID студента для редактирования: ", 1, std::numeric_limits<int>::max());
  Student* student = find_student(data, id);
  if (!student) {
    std::cout << "Студент не найден.\n";
    return;
  }
  bool changed = false;
  std::string new_name = trim(read_line("Новое имя (пусто - оставить): ", true));
  if (!new_name.empty() && new_name != student->name) {
    student->name = new_name;
    changed = true;
  }
  if (!data.groups.empty()) {
    print_groups_simple(data);
    int new_group_id = 0;
    if (read_group_id_optional(
            data, "Новый ID группы (пусто - оставить, 0 - без группы): ", new_group_id)) {
      if (new_group_id != student->group_id) {
        student->group_id = new_group_id;
        changed = true;
      }
    }
  }
  std::cout << "Студент обновлен.\n";
  if (changed) {
    autosave_or_throw(data);
  }
}

void delete_student(DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов для удаления.\n";
    return;
  }
  print_students_simple(data);
  int id = read_int("ID студента для удаления: ", 1, std::numeric_limits<int>::max());
  auto it = std::find_if(data.students.begin(), data.students.end(),
                         [id](const Student& s) { return s.id == id; });
  if (it == data.students.end()) {
    std::cout << "Студент не найден.\n";
    return;
  }
  data.students.erase(it);
  // Удаляем все оценки, связанные с этим студентом.
  size_t before = data.grades.size();
  data.grades.erase(std::remove_if(data.grades.begin(), data.grades.end(),
                                   [id](const Grade& g) { return g.student_id == id; }),
                    data.grades.end());
  size_t removed = before - data.grades.size();
  std::cout << "Студент удален. Удалено связанных оценок: " << removed << ".\n";
  autosave_or_throw(data);
}

void add_group(DataStore& data) {
  std::string name = trim(read_line("Название группы: "));
  int group_id = create_group_record(data, name);
  std::cout << "Добавлена группа с ID " << group_id << ".\n";
  autosave_or_throw(data);
}

void edit_group(DataStore& data) {
  if (data.groups.empty()) {
    std::cout << "Нет групп для редактирования.\n";
    return;
  }
  print_groups_simple(data);
  int id = read_int("ID группы для редактирования: ", 1, std::numeric_limits<int>::max());
  Group* group = find_group(data, id);
  if (!group) {
    std::cout << "Группа не найдена.\n";
    return;
  }
  bool changed = false;
  std::string new_name = trim(read_line("Новое название (пусто - оставить): ", true));
  if (!new_name.empty() && new_name != group->name) {
    group->name = new_name;
    changed = true;
  }
  std::cout << "Группа обновлена.\n";
  if (changed) {
    autosave_or_throw(data);
  }
}

void delete_group(DataStore& data) {
  if (data.groups.empty()) {
    std::cout << "Нет групп для удаления.\n";
    return;
  }
  print_groups_simple(data);
  int id = read_int("ID группы для удаления: ", 1, std::numeric_limits<int>::max());
  auto it = std::find_if(data.groups.begin(), data.groups.end(),
                         [id](const Group& g) { return g.id == id; });
  if (it == data.groups.end()) {
    std::cout << "Группа не найдена.\n";
    return;
  }
  data.groups.erase(it);
  int updated = 0;
  for (auto& student : data.students) {
    if (student.group_id == id) {
      student.group_id = 0;
      ++updated;
    }
  }
  std::cout << "Группа удалена. Студентов обновлено: " << updated << ".\n";
  autosave_or_throw(data);
}

void add_subject(DataStore& data) {
  std::string name = trim(read_line("Название предмета: "));
  Subject subject;
  subject.id = allocate_id(data.next_subject_id);
  subject.name = name;
  data.subjects.push_back(subject);
  std::cout << "Добавлен предмет с ID " << subject.id << ".\n";
  autosave_or_throw(data);
}

void edit_subject(DataStore& data) {
  if (data.subjects.empty()) {
    std::cout << "Нет предметов для редактирования.\n";
    return;
  }
  print_subjects_simple(data);
  int id = read_int("ID предмета для редактирования: ", 1, std::numeric_limits<int>::max());
  Subject* subject = find_subject(data, id);
  if (!subject) {
    std::cout << "Предмет не найден.\n";
    return;
  }
  bool changed = false;
  std::string new_name = trim(read_line("Новое название (пусто - оставить): ", true));
  if (!new_name.empty() && new_name != subject->name) {
    subject->name = new_name;
    changed = true;
  }
  std::cout << "Предмет обновлен.\n";
  if (changed) {
    autosave_or_throw(data);
  }
}

void delete_subject(DataStore& data) {
  if (data.subjects.empty()) {
    std::cout << "Нет предметов для удаления.\n";
    return;
  }
  print_subjects_simple(data);
  int id = read_int("ID предмета для удаления: ", 1, std::numeric_limits<int>::max());
  auto it = std::find_if(data.subjects.begin(), data.subjects.end(),
                         [id](const Subject& s) { return s.id == id; });
  if (it == data.subjects.end()) {
    std::cout << "Предмет не найден.\n";
    return;
  }
  data.subjects.erase(it);
  // Удаляем все оценки, связанные с этим предметом.
  size_t before = data.grades.size();
  data.grades.erase(std::remove_if(data.grades.begin(), data.grades.end(),
                                   [id](const Grade& g) { return g.subject_id == id; }),
                    data.grades.end());
  size_t removed = before - data.grades.size();
  std::cout << "Предмет удален. Удалено связанных оценок: " << removed << ".\n";
  autosave_or_throw(data);
}

void add_grade(DataStore& data) {
  if (data.students.empty()) {
    int choice = read_int("Студентов нет. Создать сейчас? 1-да, 0-нет: ", 0, 1);
    if (choice == 1) {
      add_student(data);
    }
    if (data.students.empty()) {
      std::cout << "Сначала добавьте студентов.\n";
      return;
    }
  }
  if (data.subjects.empty()) {
    int choice = read_int("Предметов нет. Создать сейчас? 1-да, 0-нет: ", 0, 1);
    if (choice == 1) {
      add_subject(data);
    }
    if (data.subjects.empty()) {
      std::cout << "Сначала добавьте предметы.\n";
      return;
    }
  }
  print_students_simple(data);
  int student_id = read_student_id_or_cancel(data, "ID студента (0 - отмена): ");
  if (student_id == 0) {
    std::cout << "Операция отменена.\n";
    return;
  }
  print_subjects_simple(data);
  int subject_id = read_subject_id_or_cancel(data, "ID предмета (0 - отмена): ");
  if (subject_id == 0) {
    std::cout << "Операция отменена.\n";
    return;
  }
  int value = read_int("Оценка (1-5): ", kMinGrade, kMaxGrade);
  Grade grade;
  grade.id = allocate_id(data.next_grade_id);
  grade.student_id = student_id;
  grade.subject_id = subject_id;
  grade.value = value;
  // Номер попытки зависит от количества прошлых оценок по предмету.
  grade.attempt = next_attempt(data, student_id, subject_id);
  data.grades.push_back(grade);
  std::cout << "Добавлена оценка с ID " << grade.id << " (попытка " << grade.attempt << ").\n";
  autosave_or_throw(data);
}

void edit_grade(DataStore& data) {
  if (data.grades.empty()) {
    std::cout << "Нет оценок для редактирования.\n";
    return;
  }
  print_grades_simple(data);
  int id = read_int("ID оценки для редактирования: ", 1, std::numeric_limits<int>::max());
  Grade* grade = find_grade(data, id);
  if (!grade) {
    std::cout << "Оценка не найдена.\n";
    return;
  }
  bool changed = false;
  int new_value = 0;
  if (read_int_optional("Новая оценка (1-5, пусто - оставить): ", kMinGrade, kMaxGrade,
                        new_value)) {
    if (new_value != grade->value) {
      grade->value = new_value;
      changed = true;
    }
  }
  std::cout << "Оценка обновлена.\n";
  if (changed) {
    autosave_or_throw(data);
  }
}

void delete_grade(DataStore& data) {
  if (data.grades.empty()) {
    std::cout << "Нет оценок для удаления.\n";
    return;
  }
  print_grades_simple(data);
  int id = read_int("ID оценки для удаления: ", 1, std::numeric_limits<int>::max());
  auto it = std::find_if(data.grades.begin(), data.grades.end(),
                         [id](const Grade& g) { return g.id == id; });
  if (it == data.grades.end()) {
    std::cout << "Оценка не найдена.\n";
    return;
  }
  data.grades.erase(it);
  std::cout << "Оценка удалена.\n";
  autosave_or_throw(data);
}

void report_overall_averages(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  std::cout << "Средние по студентам (все оценки по предметам):\n";
  const std::vector<int> widths = {4, 28, 20, 12};
  const std::vector<bool> align_right = {true, false, false, true};
  print_table_line(widths);
  print_table_row({"ID", "ФИО", "Группа", "Ср.балл"}, widths, align_right);
  print_table_line(widths);
  double total = 0.0;
  int count = 0;
  for (const auto& student : data.students) {
    double avg = average_subjects_for_student(data, student.id);
    print_table_row({std::to_string(student.id), student.name,
                     group_name_or_none(data, student.group_id), format_avg(avg)},
                    widths, align_right);
    if (avg >= 0.0) {
      total += avg;
      ++count;
    }
  }
  print_table_line(widths);
  if (count > 0) {
    std::cout << "Общий средний балл: " << format_avg(total / static_cast<double>(count)) << "\n";
  } else {
    std::cout << "Общий средний балл: нет\n";
  }
}

void report_subject_averages(const DataStore& data) {
  if (data.subjects.empty()) {
    std::cout << "Нет предметов.\n";
    return;
  }
  std::cout << "Средние по предметам (все оценки):\n";
  const std::vector<int> widths = {4, 28, 12, 10};
  const std::vector<bool> align_right = {true, false, true, true};
  print_table_line(widths);
  print_table_row({"ID", "Предмет", "Ср.балл", "Оценок"}, widths, align_right);
  print_table_line(widths);
  for (const auto& subject : data.subjects) {
    int count = 0;
    double avg = average_all_for_subject(data, subject.id, &count);
    print_table_row(
        {std::to_string(subject.id), subject.name, format_avg(avg), std::to_string(count)}, widths,
        align_right);
  }
  print_table_line(widths);
}

void report_subject_detail(const DataStore& data) {
  if (data.subjects.empty()) {
    std::cout << "Нет предметов.\n";
    return;
  }
  print_subjects_simple(data);
  int subject_id = read_int("ID предмета для подробностей: ", 1, std::numeric_limits<int>::max());
  const Subject* subject = find_subject(data, subject_id);
  if (!subject) {
    std::cout << "Предмет не найден.\n";
    return;
  }
  // Группируем оценки по студентам для выбранного предмета.
  std::map<int, std::vector<Grade>> by_student;
  for (const auto& grade : data.grades) {
    if (grade.subject_id == subject_id) {
      by_student[grade.student_id].push_back(grade);
    }
  }
  if (by_student.empty()) {
    std::cout << "Нет оценок по предмету " << subject->name << ".\n";
    return;
  }
  std::cout << "Подробности по предмету: " << subject->name << "\n";
  const std::vector<int> widths = {28, 10, 10, 36};
  const std::vector<bool> align_right = {false, true, true, false};
  print_table_line(widths);
  print_table_row({"Студент", "Ср.балл", "Последн.", "Оценки"}, widths, align_right);
  print_table_line(widths);
  for (const auto& entry : by_student) {
    const Student* student = find_student(data, entry.first);
    std::string student_name = student ? student->name : "Неизвестно";
    std::vector<Grade> grades = entry.second;
    // Сортируем попытки по порядку сдачи.
    std::sort(grades.begin(), grades.end(),
              [](const Grade& a, const Grade& b) { return a.attempt < b.attempt; });
    int sum = 0;
    int latest_value = grades.back().value;
    std::vector<int> values;
    values.reserve(grades.size());
    for (const auto& grade : grades) {
      sum += grade.value;
      values.push_back(grade.value);
    }
    double avg = static_cast<double>(sum) / static_cast<double>(grades.size());
    print_table_row(
        {student_name, format_avg(avg), std::to_string(latest_value), join_grades(values)}, widths,
        align_right);
  }
  print_table_line(widths);
}

void report_top_n(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  struct Entry {
    int student_id = 0;
    double avg = -1.0;
  };
  std::vector<Entry> entries;
  for (const auto& student : data.students) {
    double avg = average_subjects_for_student(data, student.id);
    if (avg >= 0.0) {
      entries.push_back({student.id, avg});
    }
  }
  if (entries.empty()) {
    std::cout << "Нет оценок.\n";
    return;
  }
  // Сортируем по среднему баллу по убыванию, затем по ID.
  std::sort(entries.begin(), entries.end(), [](const Entry& a, const Entry& b) {
    if (a.avg != b.avg) {
      return a.avg > b.avg;
    }
    return a.student_id < b.student_id;
  });
  int max_n = static_cast<int>(entries.size());
  int n = read_int("Топ N (1.." + std::to_string(max_n) + "): ", 1, max_n);
  std::cout << "Топ " << n << " студентов:\n";
  const std::vector<int> widths = {3, 28, 20, 12};
  const std::vector<bool> align_right = {true, false, false, true};
  print_table_line(widths);
  print_table_row({"#", "ФИО", "Группа", "Ср.балл"}, widths, align_right);
  print_table_line(widths);
  for (int i = 0; i < n; ++i) {
    const Entry& entry = entries[i];
    const Student* student = find_student(data, entry.student_id);
    std::string name = student ? student->name : "Неизвестно";
    std::string group_name = student ? group_name_or_none(data, student->group_id) : "Неизвестно";
    print_table_row({std::to_string(i + 1), name, group_name, format_avg(entry.avg)}, widths,
                    align_right);
  }
  print_table_line(widths);
}

void report_retakes(const DataStore& data) {
  if (data.students.empty() || data.subjects.empty()) {
    std::cout << "Нет студентов или предметов.\n";
    return;
  }
  std::cout << "Пересдачи (последняя оценка < " << kPassGrade << "):\n";
  std::vector<std::vector<std::string>> rows;
  for (const auto& student : data.students) {
    // Анализируем только последнюю оценку по каждому предмету.
    auto aggregates = subject_aggregates_for_student(data, student.id);
    for (const auto& entry : aggregates) {
      if (entry.second.latest_value < kPassGrade) {
        rows.push_back({student.name, subject_name_or_unknown(data, entry.first),
                        std::to_string(entry.second.latest_value)});
      }
    }
  }
  if (rows.empty()) {
    std::cout << "  Нет.\n";
    return;
  }
  const std::vector<int> widths = {28, 28, 10};
  const std::vector<bool> align_right = {false, false, true};
  print_table_line(widths);
  print_table_row({"Студент", "Предмет", "Оценка"}, widths, align_right);
  print_table_line(widths);
  for (const auto& row : rows) {
    print_table_row(row, widths, align_right);
  }
  print_table_line(widths);
}

void journal_matrix(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  if (data.subjects.empty()) {
    std::cout << "Нет предметов.\n";
    return;
  }
  int group_filter = 0;
  if (!data.groups.empty()) {
    print_groups_simple(data);
    group_filter = read_group_filter(data, "ID группы (0 - все, -1 - без группы): ");
  }
  auto students = students_for_group_sorted(data, group_filter);
  if (students.empty()) {
    std::cout << "Нет студентов для выбранного фильтра.\n";
    return;
  }
  std::cout << "Электронный журнал (последние оценки):\n";
  if (group_filter == -1) {
    std::cout << "Группа: без группы\n";
  } else if (group_filter > 0) {
    std::cout << "Группа: " << group_name_or_none(data, group_filter) << "\n";
  }

  std::vector<int> widths = {4, 24, 18};
  std::vector<bool> align_right = {true, false, false};
  std::vector<std::string> header = {"ID", "ФИО", "Группа"};
  for (const auto& subject : data.subjects) {
    widths.push_back(8);
    align_right.push_back(true);
    header.push_back(subject.name);
  }
  widths.push_back(10);
  align_right.push_back(true);
  header.push_back("Ср.балл");

  print_table_line(widths);
  print_table_row(header, widths, align_right);
  print_table_line(widths);
  for (const auto* student : students) {
    auto by_subject = grades_by_subject_for_student(data, student->id);
    std::vector<std::string> row;
    row.reserve(header.size());
    row.push_back(std::to_string(student->id));
    row.push_back(student->name);
    row.push_back(group_name_or_none(data, student->group_id));
    for (const auto& subject : data.subjects) {
      auto it = by_subject.find(subject.id);
      if (it == by_subject.end() || it->second.empty()) {
        row.push_back("-");
      } else {
        row.push_back(std::to_string(it->second.back()));
      }
    }
    row.push_back(format_avg(average_subjects_for_student(data, student->id)));
    print_table_row(row, widths, align_right);
  }
  print_table_line(widths);
}

void journal_by_subject(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  if (data.subjects.empty()) {
    std::cout << "Нет предметов.\n";
    return;
  }
  print_subjects_simple(data);
  int subject_id = read_subject_id_or_cancel(data, "ID предмета (0 - отмена): ");
  if (subject_id == 0) {
    std::cout << "Операция отменена.\n";
    return;
  }
  const Subject* subject = find_subject(data, subject_id);
  if (!subject) {
    std::cout << "Предмет не найден.\n";
    return;
  }
  int group_filter = 0;
  if (!data.groups.empty()) {
    print_groups_simple(data);
    group_filter = read_group_filter(data, "ID группы (0 - все, -1 - без группы): ");
  }
  auto students = students_for_group_sorted(data, group_filter);
  if (students.empty()) {
    std::cout << "Нет студентов для выбранного фильтра.\n";
    return;
  }
  std::cout << "Электронный журнал по предмету: " << subject->name << "\n";
  if (group_filter == -1) {
    std::cout << "Группа: без группы\n";
  } else if (group_filter > 0) {
    std::cout << "Группа: " << group_name_or_none(data, group_filter) << "\n";
  }

  const std::vector<int> widths = {4, 24, 18, 24, 10, 10, 8};
  const std::vector<bool> align_right = {true, false, false, false, true, true, true};
  print_table_line(widths);
  print_table_row({"ID", "ФИО", "Группа", "Оценки", "Ср.балл", "Последн.", "Попыток"}, widths,
                  align_right);
  print_table_line(widths);
  for (const auto* student : students) {
    std::vector<int> values = grades_for_student_subject(data, student->id, subject_id);
    std::string grades_text = values.empty() ? "нет" : join_grades(values);
    std::string latest_text = values.empty() ? "нет" : std::to_string(values.back());
    print_table_row(
        {std::to_string(student->id), student->name, group_name_or_none(data, student->group_id),
         grades_text, format_avg(average_from_values(values)), latest_text,
         std::to_string(values.size())},
        widths, align_right);
  }
  print_table_line(widths);
}

void journal_by_student(const DataStore& data) {
  if (data.students.empty()) {
    std::cout << "Нет студентов.\n";
    return;
  }
  print_students_simple(data);
  int student_id = read_student_id_or_cancel(data, "ID студента (0 - отмена): ");
  if (student_id == 0) {
    std::cout << "Операция отменена.\n";
    return;
  }
  const Student* student = find_student(data, student_id);
  if (!student) {
    std::cout << "Студент не найден.\n";
    return;
  }
  if (data.subjects.empty()) {
    std::cout << "Нет предметов.\n";
    return;
  }
  std::cout << "Электронный журнал студента: " << student->name << "\n";
  std::cout << "Группа: " << group_name_or_none(data, student->group_id) << "\n";

  const std::vector<int> widths = {4, 26, 24, 10, 10, 8};
  const std::vector<bool> align_right = {true, false, false, true, true, true};
  print_table_line(widths);
  print_table_row({"ID", "Предмет", "Оценки", "Ср.балл", "Последн.", "Попыток"}, widths,
                  align_right);
  print_table_line(widths);
  for (const auto& subject : data.subjects) {
    std::vector<int> values = grades_for_student_subject(data, student->id, subject.id);
    std::string grades_text = values.empty() ? "нет" : join_grades(values);
    std::string latest_text = values.empty() ? "нет" : std::to_string(values.back());
    print_table_row(
        {std::to_string(subject.id), subject.name, grades_text,
         format_avg(average_from_values(values)), latest_text, std::to_string(values.size())},
        widths, align_right);
  }
  print_table_line(widths);
  std::cout << "Средний балл по предметам: "
            << format_avg(average_subjects_for_student(data, student->id)) << "\n";
}

void journal_menu(const DataStore& data) {
  while (true) {
    std::cout << "\n[Электронный журнал]\n"
              << "1) Сводный журнал (последние оценки)\n"
              << "2) Журнал по предмету (все попытки)\n"
              << "3) Журнал по студенту (все попытки)\n"
              << "0) Назад\n";
    int choice = read_int("Выберите: ", 0, 3);
    switch (choice) {
      case 1:
        journal_matrix(data);
        break;
      case 2:
        journal_by_subject(data);
        break;
      case 3:
        journal_by_student(data);
        break;
      case 0:
        return;
      default:
        break;
    }
  }
}

void students_menu(DataStore& data) {
  while (true) {
    std::cout << "\n[Студенты]\n"
              << "1) Добавить студента\n"
              << "2) Редактировать студента\n"
              << "3) Удалить студента\n"
              << "4) Список студентов\n"
              << "5) Поиск, фильтры и сортировка\n"
              << "0) Назад\n";
    int choice = read_int("Выберите: ", 0, 5);
    switch (choice) {
      case 1:
        add_student(data);
        break;
      case 2:
        edit_student(data);
        break;
      case 3:
        delete_student(data);
        break;
      case 4:
        list_students_detailed(data);
        break;
      case 5:
        students_search_menu(data);
        break;
      case 0:
        return;
      default:
        break;
    }
  }
}

void groups_menu(DataStore& data) {
  while (true) {
    std::cout << "\n[Группы]\n"
              << "1) Добавить группу\n"
              << "2) Редактировать группу\n"
              << "3) Удалить группу\n"
              << "4) Список групп\n"
              << "5) Добавить студента в группу\n"
              << "0) Назад\n";
    int choice = read_int("Выберите: ", 0, 5);
    switch (choice) {
      case 1:
        add_group(data);
        break;
      case 2:
        edit_group(data);
        break;
      case 3:
        delete_group(data);
        break;
      case 4:
        print_groups_simple(data);
        break;
      case 5:
        add_student_to_group(data);
        break;
      case 0:
        return;
      default:
        break;
    }
  }
}

void subjects_menu(DataStore& data) {
  while (true) {
    std::cout << "\n[Предметы]\n"
              << "1) Добавить предмет\n"
              << "2) Редактировать предмет\n"
              << "3) Удалить предмет\n"
              << "4) Список предметов\n"
              << "0) Назад\n";
    int choice = read_int("Выберите: ", 0, 4);
    switch (choice) {
      case 1:
        add_subject(data);
        break;
      case 2:
        edit_subject(data);
        break;
      case 3:
        delete_subject(data);
        break;
      case 4:
        print_subjects_simple(data);
        break;
      case 0:
        return;
      default:
        break;
    }
  }
}

void grades_menu(DataStore& data) {
  while (true) {
    std::cout << "\n[Оценки]\n"
              << "1) Добавить оценку\n"
              << "2) Редактировать оценку\n"
              << "3) Удалить оценку\n"
              << "4) Список оценок\n"
              << "0) Назад\n";
    int choice = read_int("Выберите: ", 0, 4);
    switch (choice) {
      case 1:
        add_grade(data);
        break;
      case 2:
        edit_grade(data);
        break;
      case 3:
        delete_grade(data);
        break;
      case 4:
        print_grades_simple(data);
        break;
      case 0:
        return;
      default:
        break;
    }
  }
}

void reports_menu(DataStore& data) {
  while (true) {
    std::cout << "\n[Отчеты]\n"
              << "1) Средние по студентам\n"
              << "2) Средние по предметам\n"
              << "3) Подробности по предмету\n"
              << "4) Топ-N студентов\n"
              << "5) Пересдачи\n"
              << "0) Назад\n";
    int choice = read_int("Выберите: ", 0, 5);
    switch (choice) {
      case 1:
        report_overall_averages(data);
        break;
      case 2:
        report_subject_averages(data);
        break;
      case 3:
        report_subject_detail(data);
        break;
      case 4:
        report_top_n(data);
        break;
      case 5:
        report_retakes(data);
        break;
      case 0:
        return;
      default:
        break;
    }
  }
}
