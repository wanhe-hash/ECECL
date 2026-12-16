// ExcelParser：Excel 解析工具类（仅支持 .xlsx），基于 OpenXLSX 库实现

#pragma once

#include <map>
#include <string>
#include <vector>

class ExcelParser {
public:
    // 获取指定 Excel 文件的所有 worksheet 名称
    static std::vector<std::string> getWorksheetNames(const std::string& filePath);

    // 解析指定 worksheet 的所有数据：行间用 '\n' 分隔，字段间用 ',' 分隔，第一行为标题
    static std::string parseWorksheetData(const std::string& filePath, const std::string& worksheetName);

    // 解析指定 Excel 文件中所有 worksheet 的所有数据，key 为工作表名称
    static std::map<std::string, std::string> parseAllWorksheetsData(const std::string& filePath);
};
