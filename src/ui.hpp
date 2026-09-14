#pragma once

#include "model.hpp"

struct InputClosed {};

std::string read_line(const std::string& prompt, bool allow_empty = false);
int read_int(const std::string& prompt, int min_value, int max_value);
bool read_int_optional(const std::string& prompt, int min_value, int max_value, int& out);
bool read_double_optional(const std::string& prompt, double min_value, double max_value,
                          double& out);
void print_table_row(const std::vector<std::string>& cols, const std::vector<int>& widths,
                     const std::vector<bool>& align_right);
void print_table_row(const std::vector<std::string>& cols, const std::vector<int>& widths);
void print_table_line(const std::vector<int>& widths);
int read_group_id_allow_none(const DataStore& data, const std::string& prompt);
bool read_group_id_optional(const DataStore& data, const std::string& prompt, int& out);
int read_student_id_or_cancel(const DataStore& data, const std::string& prompt);
int read_subject_id_or_cancel(const DataStore& data, const std::string& prompt);
int read_group_filter(const DataStore& data, const std::string& prompt);
void print_students_simple(const DataStore& data);
void print_groups_simple(const DataStore& data);
void print_subjects_simple(const DataStore& data);
void print_grades_simple(const DataStore& data);
void list_students_detailed(const DataStore& data);
void print_student_results(const DataStore& data, const std::vector<StudentResult>& results);
int read_group_for_new_student(DataStore& data);
void students_search_menu(const DataStore& data);
void add_student(DataStore& data);
void add_student_to_group(DataStore& data);
void edit_student(DataStore& data);
void delete_student(DataStore& data);
void add_group(DataStore& data);
void edit_group(DataStore& data);
void delete_group(DataStore& data);
void add_subject(DataStore& data);
void edit_subject(DataStore& data);
void delete_subject(DataStore& data);
void add_grade(DataStore& data);
void edit_grade(DataStore& data);
void delete_grade(DataStore& data);
void report_overall_averages(const DataStore& data);
void report_subject_averages(const DataStore& data);
void report_subject_detail(const DataStore& data);
void report_top_n(const DataStore& data);
void report_retakes(const DataStore& data);
void journal_matrix(const DataStore& data);
void journal_by_subject(const DataStore& data);
void journal_by_student(const DataStore& data);
void journal_menu(const DataStore& data);
void students_menu(DataStore& data);
void groups_menu(DataStore& data);
void subjects_menu(DataStore& data);
void grades_menu(DataStore& data);
void reports_menu(DataStore& data);
