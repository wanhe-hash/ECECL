// ExcelParser 实现：使用 OpenXLSX 解析 .xlsx 文件内容

#include "ExcelParser.h"

#include <OpenXLSX.hpp>

#include <algorithm>
#include <iomanip>
#include <map>
#include <sstream>
#include <utility>
#include <vector>

namespace {
// 将单元格的值转换为字符串，空单元格返回空字符串
std::string cellValueToString(const OpenXLSX::XLCellValueProxy& value) {
    switch (value.type()) {
        case OpenXLSX::XLValueType::Empty:
            return "";
        case OpenXLSX::XLValueType::Float: {
            // 浮点数按默认格式输出，例如 0.5 而不是 0.500000
            std::ostringstream oss;
            oss << std::setprecision(15) << value.get<double>();
            return oss.str();
        }
        default:
            return value.getString();
    }
}

// 解析单个工作表的所有数据并序列化为字符串
std::string parseWorksheetToString(const OpenXLSX::XLWorksheet& worksheet) {
    // 最大行号与最大列号（行列号从 1 开始）
    uint32_t maxRow    = worksheet.rowCount();
    uint16_t maxColumn = 0;

    // 按行缓存实际存在的单元格：行号 -> (列号 -> 单元格值)
    std::map<uint32_t, std::map<uint16_t, std::string>> sheetData;
    for (auto& row : worksheet.rows()) {
        const uint32_t rowNumber = row.rowNumber();
        if (rowNumber < 1) continue;
        maxRow = std::max(maxRow, rowNumber);

        std::map<uint16_t, std::string> rowData;
        for (auto& cell : row.cells()) {
            const uint16_t column = cell.cellReference().column();
            if (column < 1) continue;
            rowData[column] = cellValueToString(cell.value());
            maxColumn = std::max(maxColumn, column);
        }
        if (!rowData.empty()) sheetData.emplace(rowNumber, std::move(rowData));
    }

    if (maxRow == 0 || maxColumn == 0) return "";

    // 逐行拼装，缺失的单元格补空字符串保证列数一致
    std::vector<std::string> lines(maxRow);
    for (uint32_t rowNumber = 1; rowNumber <= maxRow; ++rowNumber) {
        std::string& line = lines[rowNumber - 1];
        line.reserve(static_cast<size_t>(maxColumn) * 8);

        auto rowIt = sheetData.find(rowNumber);
        for (uint16_t column = 1; column <= maxColumn; ++column) {
            if (column > 1) line += ',';
            if (rowIt == sheetData.end()) continue;
            auto cellIt = rowIt->second.find(column);
            if (cellIt != rowIt->second.end()) line += cellIt->second;
        }
    }

    // 行与行之间用换行符分隔
    std::string result;
    size_t totalSize = 0;
    for (const auto& line : lines) totalSize += line.size() + 1;
    result.reserve(totalSize);
    for (size_t index = 0; index < lines.size(); ++index) {
        if (index > 0) result += '\n';
        result += lines[index];
    }
    return result;
}
}  // namespace

// 获取指定 Excel 文件的所有 worksheet 名称
std::vector<std::string> ExcelParser::getWorksheetNames(const std::string& filePath) {
    OpenXLSX::XLDocument document;
    document.open(filePath);
    return document.workbook().sheetNames();
}

// 解析指定 worksheet 的所有数据，返回字符串格式
std::string ExcelParser::parseWorksheetData(const std::string& filePath, const std::string& worksheetName) {
    OpenXLSX::XLDocument document;
    document.open(filePath);
    const OpenXLSX::XLWorksheet worksheet = document.workbook().worksheet(worksheetName);
    return parseWorksheetToString(worksheet);
}

// 解析指定 Excel 文件中所有 worksheet 的所有数据
std::map<std::string, std::string> ExcelParser::parseAllWorksheetsData(const std::string& filePath) {
    OpenXLSX::XLDocument document;
    document.open(filePath);

    std::map<std::string, std::string> worksheetsData;
    for (const auto& worksheetName : document.workbook().sheetNames()) {
        const OpenXLSX::XLWorksheet worksheet = document.workbook().worksheet(worksheetName);
        worksheetsData.emplace(worksheetName, parseWorksheetToString(worksheet));
    }
    return worksheetsData;
}
