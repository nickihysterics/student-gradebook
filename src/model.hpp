#pragma once

#include <map>
#include <string>
#include <vector>

struct Student {
  int id = 0;
  std::string name;
  int group_id = 0;
};

struct Group {
  int id = 0;
  std::string name;
};

struct Subject {
  int id = 0;
  std::string name;
};

struct Grade {
  int id = 0;
  int student_id = 0;
  int subject_id = 0;
  int value = 0;
  int attempt = 0;
};

struct DataStore {
  std::vector<Student> students;
  std::vector<Group> groups;
  std::vector<Subject> subjects;
  std::vector<Grade> grades;
  int next_student_id = 1;
  int next_group_id = 1;
  int next_subject_id = 1;
  int next_grade_id = 1;
};

struct SubjectAggregate {
  int sum = 0;
  int count = 0;
  int latest_grade_id = 0;
  int latest_value = 0;
  int latest_attempt = 0;
};

struct StudentResult {
  const Student* student = nullptr;
  double avg = -1.0;
};

inline constexpr int kMinGrade = 1;
inline constexpr int kMaxGrade = 5;
inline constexpr int kPassGrade = 3;
inline constexpr char kCsvDelim = ';';
