// ExcelParser 单元测试：基于 gtest 框架，覆盖正常、异常、边界情况，
// 包含多 worksheet、多数据类型（空值、整数、浮点数、布尔值、字符串）的验证

#include "ExcelParser.h"

#include <gtest/gtest.h>

#include <string>
#include <vector>

namespace {
// 获取测试数据文件路径（与测试源文件同目录）
std::string testFile(const std::string& name) {
    std::string file = __FILE__;
    const size_t pos = file.find_last_of('/');
    const std::string dir = pos == std::string::npos ? "." : file.substr(0, pos);
    return dir + "/" + name;
}
}  // namespace

// ---------- getWorksheetNames：正常情况 ----------

// 获取所有 worksheet 名称，顺序与创建顺序一致
TEST(ExcelParserTest, GetWorksheetNames) {
    const std::vector<std::string> names = ExcelParser::getWorksheetNames(testFile("test_data.xlsx"));
    ASSERT_EQ(names.size(), 5u);
    EXPECT_EQ(names[0], "Sheet1");
    EXPECT_EQ(names[1], "DataTypes");
    EXPECT_EQ(names[2], "Sparse");
    EXPECT_EQ(names[3], "SpecialChars");
    EXPECT_EQ(names[4], "EmptySheet");
}

// ---------- getWorksheetNames：异常情况 ----------

// 文件不存在时抛出异常
TEST(ExcelParserTest, GetWorksheetNamesFileNotExist) {
    EXPECT_ANY_THROW(ExcelParser::getWorksheetNames(testFile("not_exist_file.xlsx")));
}

// 文件内容非法（不是 xlsx 格式）时抛出异常
TEST(ExcelParserTest, GetWorksheetNamesInvalidFile) {
    EXPECT_ANY_THROW(ExcelParser::getWorksheetNames(testFile("invalid.xlsx")));
}

// ---------- parseWorksheetData：正常情况 ----------

// 解析纯整数工作表，与需求文档示例一致
TEST(ExcelParserTest, ParseWorksheetDataInteger) {
    EXPECT_EQ(ExcelParser::parseWorksheetData(testFile("test_data.xlsx"), "Sheet1"), "1,2,3\n4,5,6\n7,8,9");
}

// 解析包含多种数据类型的工作表：字符串、整数、浮点数、布尔值、空值
TEST(ExcelParserTest, ParseWorksheetDataMixedTypes) {
    const std::string expected =
        "text,integer,float,boolean,empty\n"
        "hello,42,3.14,true,\n"
        "world,-7,0.5,false,";
    EXPECT_EQ(ExcelParser::parseWorksheetData(testFile("test_data.xlsx"), "DataTypes"), expected);
}

// 解析稀疏单元格工作表，缺失单元格补空字符串，行列数与工作表一致
TEST(ExcelParserTest, ParseWorksheetDataSparseCells) {
    EXPECT_EQ(ExcelParser::parseWorksheetData(testFile("test_data.xlsx"), "Sparse"), "a,,c\n,,\nd,,");
}

// 解析特殊字符工作表：中文、符号、含逗号的值、XML 特殊字符、emoji、空格、空字符串
TEST(ExcelParserTest, ParseWorksheetDataSpecialChars) {
    const std::string expected =
        "中文,符号,逗号,xml\n"
        "你好,@#$%^&*,a,b,<>&\"'\n"
        "测试🎉,  空格  ,,";
    EXPECT_EQ(ExcelParser::parseWorksheetData(testFile("test_data.xlsx"), "SpecialChars"), expected);
}

// ---------- parseWorksheetData：边界情况 ----------

// 解析空工作表返回空字符串
TEST(ExcelParserTest, ParseWorksheetDataEmptySheet) {
    EXPECT_EQ(ExcelParser::parseWorksheetData(testFile("test_data.xlsx"), "EmptySheet"), "");
}

// ---------- parseWorksheetData：异常情况 ----------

// 指定的工作表不存在时抛出异常
TEST(ExcelParserTest, ParseWorksheetDataSheetNotExist) {
    EXPECT_ANY_THROW(ExcelParser::parseWorksheetData(testFile("test_data.xlsx"), "NotExistSheet"));
}

// 文件不存在时抛出异常
TEST(ExcelParserTest, ParseWorksheetDataFileNotExist) {
    EXPECT_ANY_THROW(ExcelParser::parseWorksheetData(testFile("not_exist_file.xlsx"), "Sheet1"));
}

// 文件内容非法时抛出异常
TEST(ExcelParserTest, ParseWorksheetDataInvalidFile) {
    EXPECT_ANY_THROW(ExcelParser::parseWorksheetData(testFile("invalid.xlsx"), "Sheet1"));
}

// ---------- parseAllWorksheetsData ----------

// 解析所有 worksheet 的数据，key 为工作表名称，value 与单表解析结果一致
TEST(ExcelParserTest, ParseAllWorksheetsData) {
    const std::map<std::string, std::string> data = ExcelParser::parseAllWorksheetsData(testFile("test_data.xlsx"));

    ASSERT_EQ(data.size(), 5u);
    EXPECT_EQ(data.at("Sheet1"), "1,2,3\n4,5,6\n7,8,9");
    EXPECT_EQ(data.at("DataTypes"),
              "text,integer,float,boolean,empty\nhello,42,3.14,true,\nworld,-7,0.5,false,");
    EXPECT_EQ(data.at("Sparse"), "a,,c\n,,\nd,,");
    EXPECT_EQ(data.at("SpecialChars"),
              "中文,符号,逗号,xml\n你好,@#$%^&*,a,b,<>&\"'\n测试🎉,  空格  ,,");
    EXPECT_EQ(data.at("EmptySheet"), "");
}

// 文件不存在时抛出异常
TEST(ExcelParserTest, ParseAllWorksheetsDataFileNotExist) {
    EXPECT_ANY_THROW(ExcelParser::parseAllWorksheetsData(testFile("not_exist_file.xlsx")));
}
