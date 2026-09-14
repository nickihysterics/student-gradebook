#pragma once

#include <string>

#include "model.hpp"

// Paths are relative to the working directory unless overridden by CLI options.
extern std::string kDataDir;
extern std::string kExportDir;
std::string db_path();
std::string export_path(const std::string& filename);
void ensure_storage_dirs();
bool save_data(const DataStore& data, const std::string& path);
bool load_data(DataStore& data, const std::string& path);
void autosave_or_throw(const DataStore& data);
std::string csv_escape(const std::string& text, char delim);
void export_csv(const DataStore& data);
DataStore demo_data();
