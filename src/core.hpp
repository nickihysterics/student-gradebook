#pragma once

#include "model.hpp"

std::string trim(const std::string& input);
std::string fold_search_case(const std::string& input);
bool parse_int(const std::string& text, int& value);
bool parse_double(const std::string& text, double& value);
Student* find_student(DataStore& data, int id);
const Student* find_student(const DataStore& data, int id);
Group* find_group(DataStore& data, int id);
const Group* find_group(const DataStore& data, int id);
Subject* find_subject(DataStore& data, int id);
const Subject* find_subject(const DataStore& data, int id);
Grade* find_grade(DataStore& data, int id);
const Grade* find_grade(const DataStore& data, int id);
int next_attempt(const DataStore& data, int student_id, int subject_id);
double average_subjects_for_student(const DataStore& data, int student_id);
double average_all_for_subject(const DataStore& data, int subject_id, int* count_out);
std::string format_avg(double value);
size_t utf8_length(const std::string& text);
std::string utf8_truncate(const std::string& text, size_t max_chars);
std::string fit_cell(const std::string& text, size_t width);
std::string pad_right_utf8(const std::string& text, size_t width);
std::string pad_left_utf8(const std::string& text, size_t width);
std::string join_grades(const std::vector<int>& values);
double average_from_values(const std::vector<int>& values);
std::vector<int> grades_for_student_subject(const DataStore& data, int student_id, int subject_id);
bool matches_group_filter(const Student& student, int group_filter);
std::vector<const Student*> students_for_group_sorted(const DataStore& data, int group_filter);
std::string student_name_or_unknown(const DataStore& data, int id);
std::string subject_name_or_unknown(const DataStore& data, int id);
std::string group_name_or_none(const DataStore& data, int id);
std::vector<StudentResult> filter_students(const DataStore& data, int group_filter,
                                           const std::string& name_query, bool use_min_avg,
                                           double min_avg);
int create_student_record(DataStore& data, const std::string& name, int group_id);
int create_group_record(DataStore& data, const std::string& name);
std::map<int, SubjectAggregate> subject_aggregates_for_student(const DataStore& data,
                                                               int student_id);
std::map<int, std::vector<int>> grades_by_subject_for_student(const DataStore& data,
                                                              int student_id);
int allocate_id(int& next_id);
