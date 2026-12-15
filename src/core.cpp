#include "core.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <limits>
#include <sstream>
#include <stdexcept>

std::string trim(const std::string& input) {
  size_t start = 0;
  while (start < input.size() && std::isspace(static_cast<unsigned char>(input[start]))) {
    ++start;
  }
  size_t end = input.size();
  while (end > start && std::isspace(static_cast<unsigned char>(input[end - 1]))) {
    --end;
  }
  return input.substr(start, end - start);
}

// Simple case folding for ASCII and Russian letters in UTF-8; no locale dependency.
std::string fold_search_case(const std::string& input) {
  std::string out;
  for (size_t i = 0; i < input.size(); ++i) {
    auto c = static_cast<unsigned char>(input[i]);
    if (c < 128) {
      out.push_back(static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c));
    } else if (c == 0xD0 && i + 1 < input.size()) {
      auto next = static_cast<unsigned char>(input[i + 1]);
      if (next == 0x81) {
        out += "ё";
        ++i;
      } else if (next >= 0x90 && next <= 0x9F) {
        out.push_back(char(0xD0));
        out.push_back(char(next + 32));
        ++i;
      } else if (next >= 0xA0 && next <= 0xAF) {
        out.push_back(char(0xD1));
        out.push_back(char(next - 32));
        ++i;
      } else
        out.push_back(static_cast<char>(c));
    } else
      out.push_back(static_cast<char>(c));
  }
  return out;
}

bool parse_int(const std::string& text, int& value) {
  try {
    size_t pos = 0;
    int parsed = std::stoi(text, &pos);
    if (pos != text.size()) {
      return false;
    }
    value = parsed;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

bool parse_double(const std::string& text, double& value) {
  if (text.find_first_not_of("+-0123456789.,eE") != std::string::npos) {
    return false;
  }
  std::string normalized = text;
  std::replace(normalized.begin(), normalized.end(), ',', '.');
  try {
    size_t pos = 0;
    double parsed = std::stod(normalized, &pos);
    if (pos != text.size() || !std::isfinite(parsed)) {
      return false;
    }
    value = parsed;
    return true;
  } catch (const std::invalid_argument&) {
    return false;
  } catch (const std::out_of_range&) {
    return false;
  }
}

Student* find_student(DataStore& data, int id) {
  for (auto& student : data.students) {
    if (student.id == id) {
      return &student;
    }
  }
  return nullptr;
}

const Student* find_student(const DataStore& data, int id) {
  for (const auto& student : data.students) {
    if (student.id == id) {
      return &student;
    }
  }
  return nullptr;
}

Group* find_group(DataStore& data, int id) {
  for (auto& group : data.groups) {
    if (group.id == id) {
      return &group;
    }
  }
  return nullptr;
}

const Group* find_group(const DataStore& data, int id) {
  for (const auto& group : data.groups) {
    if (group.id == id) {
      return &group;
    }
  }
  return nullptr;
}

Subject* find_subject(DataStore& data, int id) {
  for (auto& subject : data.subjects) {
    if (subject.id == id) {
      return &subject;
    }
  }
  return nullptr;
}

const Subject* find_subject(const DataStore& data, int id) {
  for (const auto& subject : data.subjects) {
    if (subject.id == id) {
      return &subject;
    }
  }
  return nullptr;
}

Grade* find_grade(DataStore& data, int id) {
  for (auto& grade : data.grades) {
    if (grade.id == id) {
      return &grade;
    }
  }
  return nullptr;
}

const Grade* find_grade(const DataStore& data, int id) {
  for (const auto& grade : data.grades) {
    if (grade.id == id) {
      return &grade;
    }
  }
  return nullptr;
}

int next_attempt(const DataStore& data, int student_id, int subject_id) {
  int attempt = 1;
  for (const auto& grade : data.grades) {
    if (grade.student_id == student_id && grade.subject_id == subject_id) {
      // Берем максимальный номер попытки по имеющимся оценкам.
      attempt =
          std::max(attempt, (grade.attempt >= std::numeric_limits<int>::max() - 1
                                 ? throw std::runtime_error("Исчерпан диапазон номеров попыток.")
                                 : grade.attempt + 1));
    }
  }
  return attempt;
}

double average_subjects_for_student(const DataStore& data, int student_id) {
  auto aggregates = subject_aggregates_for_student(data, student_id);
  if (aggregates.empty()) {
    return -1.0;
  }
  double sum = 0.0;
  int count = 0;
  for (const auto& entry : aggregates) {
    const SubjectAggregate& agg = entry.second;
    if (agg.count > 0) {
      sum += static_cast<double>(agg.sum) / static_cast<double>(agg.count);
      ++count;
    }
  }
  if (count == 0) {
    return -1.0;
  }
  return sum / static_cast<double>(count);
}

double average_all_for_subject(const DataStore& data, int subject_id, int* count_out) {
  int sum = 0;
  int count = 0;
  for (const auto& grade : data.grades) {
    if (grade.subject_id == subject_id) {
      sum += grade.value;
      ++count;
    }
  }
  if (count_out) {
    *count_out = count;
  }
  if (count == 0) {
    return -1.0;
  }
  return static_cast<double>(sum) / static_cast<double>(count);
}

std::string format_avg(double value) {
  if (value < 0.0) {
    return "нет";
  }
  std::ostringstream out;
  out << std::fixed << std::setprecision(2) << value;
  return out.str();
}

size_t utf8_length(const std::string& text) {
  size_t count = 0;
  for (unsigned char c : text) {
    if ((c & 0xC0) != 0x80) {
      ++count;
    }
  }
  return count;
}

std::string utf8_truncate(const std::string& text, size_t max_chars) {
  if (max_chars == 0) {
    return std::string();
  }
  size_t count = 0;
  size_t i = 0;
  for (; i < text.size(); ++i) {
    unsigned char c = static_cast<unsigned char>(text[i]);
    if ((c & 0xC0) != 0x80) {
      if (count == max_chars) {
        break;
      }
      ++count;
    }
  }
  return text.substr(0, i);
}

std::string fit_cell(const std::string& text, size_t width) {
  if (utf8_length(text) <= width) {
    return text;
  }
  if (width <= 3) {
    return utf8_truncate(text, width);
  }
  return utf8_truncate(text, width - 3) + "...";
}

std::string pad_right_utf8(const std::string& text, size_t width) {
  size_t len = utf8_length(text);
  if (len >= width) {
    return text;
  }
  return text + std::string(width - len, ' ');
}

std::string pad_left_utf8(const std::string& text, size_t width) {
  size_t len = utf8_length(text);
  if (len >= width) {
    return text;
  }
  return std::string(width - len, ' ') + text;
}

std::string join_grades(const std::vector<int>& values) {
  std::ostringstream out;
  for (size_t i = 0; i < values.size(); ++i) {
    if (i > 0) {
      out << ", ";
    }
    out << values[i];
  }
  return out.str();
}

double average_from_values(const std::vector<int>& values) {
  if (values.empty()) {
    return -1.0;
  }
  int sum = 0;
  for (int value : values) {
    sum += value;
  }
  return static_cast<double>(sum) / static_cast<double>(values.size());
}

std::vector<int> grades_for_student_subject(const DataStore& data, int student_id, int subject_id) {
  std::vector<Grade> grades;
  for (const auto& grade : data.grades) {
    if (grade.student_id == student_id && grade.subject_id == subject_id) {
      grades.push_back(grade);
    }
  }
  std::sort(grades.begin(), grades.end(),
            [](const Grade& a, const Grade& b) { return a.attempt < b.attempt; });
  std::vector<int> values;
  values.reserve(grades.size());
  for (const auto& grade : grades) {
    values.push_back(grade.value);
  }
  return values;
}

bool matches_group_filter(const Student& student, int group_filter) {
  if (group_filter == 0) {
    return true;
  }
  if (group_filter == -1) {
    return student.group_id == 0;
  }
  return student.group_id == group_filter;
}

std::vector<const Student*> students_for_group_sorted(const DataStore& data, int group_filter) {
  std::vector<const Student*> result;
  for (const auto& student : data.students) {
    if (matches_group_filter(student, group_filter)) {
      result.push_back(&student);
    }
  }
  std::sort(result.begin(), result.end(), [](const Student* a, const Student* b) {
    std::string a_name = fold_search_case(a->name);
    std::string b_name = fold_search_case(b->name);
    if (a_name != b_name) {
      return a_name < b_name;
    }
    return a->id < b->id;
  });
  return result;
}

std::string student_name_or_unknown(const DataStore& data, int id) {
  const Student* student = find_student(data, id);
  return student ? student->name : "Неизвестно";
}

std::string subject_name_or_unknown(const DataStore& data, int id) {
  const Subject* subject = find_subject(data, id);
  return subject ? subject->name : "Неизвестно";
}

std::string group_name_or_none(const DataStore& data, int id) {
  if (id == 0) {
    return "Без группы";
  }
  const Group* group = find_group(data, id);
  return group ? group->name : "Неизвестная группа";
}

std::vector<StudentResult> filter_students(const DataStore& data, int group_filter,
                                           const std::string& name_query, bool use_min_avg,
                                           double min_avg) {
  std::vector<StudentResult> results;
  std::string name_query_lower = fold_search_case(trim(name_query));
  for (const auto& student : data.students) {
    if (group_filter == -1 && student.group_id != 0) {
      continue;
    }
    if (group_filter > 0 && student.group_id != group_filter) {
      continue;
    }
    if (!name_query_lower.empty()) {
      std::string name_lower = fold_search_case(student.name);
      if (name_lower.find(name_query_lower) == std::string::npos) {
        continue;
      }
    }
    double avg = average_subjects_for_student(data, student.id);
    if (use_min_avg) {
      if (avg < 0.0 || avg < min_avg) {
        continue;
      }
    }
    results.push_back({&student, avg});
  }
  return results;
}

int create_student_record(DataStore& data, const std::string& name, int group_id) {
  Student student;
  student.id = allocate_id(data.next_student_id);
  student.name = name;
  student.group_id = group_id;
  data.students.push_back(student);
  return student.id;
}

int create_group_record(DataStore& data, const std::string& name) {
  Group group;
  group.id = allocate_id(data.next_group_id);
  group.name = name;
  data.groups.push_back(group);
  return group.id;
}

std::map<int, SubjectAggregate> subject_aggregates_for_student(const DataStore& data,
                                                               int student_id) {
  std::map<int, SubjectAggregate> aggregates;
  for (const auto& grade : data.grades) {
    if (grade.student_id != student_id) {
      continue;
    }
    SubjectAggregate& agg = aggregates[grade.subject_id];
    agg.sum += grade.value;
    agg.count += 1;
    if (grade.attempt > agg.latest_attempt) {
      agg.latest_grade_id = grade.id;
      agg.latest_value = grade.value;
      agg.latest_attempt = grade.attempt;
    }
  }
  return aggregates;
}

std::map<int, std::vector<int>> grades_by_subject_for_student(const DataStore& data,
                                                              int student_id) {
  std::map<int, std::vector<Grade>> by_subject;
  for (const auto& grade : data.grades) {
    if (grade.student_id == student_id) {
      by_subject[grade.subject_id].push_back(grade);
    }
  }
  std::map<int, std::vector<int>> result;
  for (auto& entry : by_subject) {
    auto& grades = entry.second;
    std::sort(grades.begin(), grades.end(),
              [](const Grade& a, const Grade& b) { return a.attempt < b.attempt; });
    std::vector<int> values;
    values.reserve(grades.size());
    for (const auto& grade : grades) {
      values.push_back(grade.value);
    }
    result[entry.first] = std::move(values);
  }
  return result;
}

int allocate_id(int& next_id) {
  if (next_id <= 0 || next_id >= std::numeric_limits<int>::max())
    throw std::runtime_error("Исчерпан диапазон идентификаторов.");
  return next_id++;
}
