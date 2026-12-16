// gen_test_xlsx：生成 ExcelParser 单元测试所需的测试 Excel 文件
// 生成内容：
//   test_data.xlsx：包含 Sheet1、DataTypes、Sparse、EmptySheet 四个工作表
//   invalid.xlsx：非法文件（内容为纯文本，用于测试异常场景）

#include <OpenXLSX.hpp>

#include <fstream>
#include <iostream>
#include <string>

#include <dirent.h>

// 获取当前源文件所在目录
static std::string sourceDir() {
    std::string file = __FILE__;
    const size_t pos = file.find_last_of('/');
    return pos == std::string::npos ? "." : file.substr(0, pos);
}

int main() {
    const std::string dir = sourceDir();

    // 1. 生成 test_data.xlsx
    const std::string dataFile = dir + "/test_data.xlsx";
    {
        OpenXLSX::XLDocument document;
        document.create(dataFile);
        auto workbook = document.workbook();

        // Sheet1：与需求文档示例一致的三行三列数据
        auto sheet1 = workbook.worksheet("Sheet1");
        for (uint32_t row = 1; row <= 3; ++row)
            for (uint16_t col = 1; col <= 3; ++col)
                sheet1.cell(row, col).value() = static_cast<int64_t>((row - 1) * 3 + col);

        // DataTypes：覆盖字符串、整数（含负数）、浮点数、布尔值、空值
        workbook.addWorksheet("DataTypes");
        auto dataTypes = workbook.worksheet("DataTypes");
        dataTypes.cell(1, 1).value() = "text";
        dataTypes.cell(1, 2).value() = "integer";
        dataTypes.cell(1, 3).value() = "float";
        dataTypes.cell(1, 4).value() = "boolean";
        dataTypes.cell(1, 5).value() = "empty";

        dataTypes.cell(2, 1).value() = "hello";
        dataTypes.cell(2, 2).value() = static_cast<int64_t>(42);
        dataTypes.cell(2, 3).value() = 3.14;
        dataTypes.cell(2, 4).value() = true;
        // (2,5) 不写，保持为空单元格

        dataTypes.cell(3, 1).value() = "world";
        dataTypes.cell(3, 2).value() = static_cast<int64_t>(-7);
        dataTypes.cell(3, 3).value() = 0.5;
        dataTypes.cell(3, 4).value() = false;
        // (3,5) 不写，保持为空单元格

        // Sparse：稀疏单元格，验证缺失单元格补空字符串
        workbook.addWorksheet("Sparse");
        auto sparse = workbook.worksheet("Sparse");
        sparse.cell(1, 1).value() = "a";
        sparse.cell(1, 3).value() = "c";
        sparse.cell(3, 1).value() = "d";

        // SpecialChars：特殊字符，验证中文、符号、含逗号的值、XML 特殊字符、emoji
        workbook.addWorksheet("SpecialChars");
        auto special = workbook.worksheet("SpecialChars");
        special.cell(1, 1).value() = "中文";
        special.cell(1, 2).value() = "符号";
        special.cell(1, 3).value() = "逗号";
        special.cell(1, 4).value() = "xml";

        special.cell(2, 1).value() = "你好";
        special.cell(2, 2).value() = "@#$%^&*";
        special.cell(2, 3).value() = "a,b";
        special.cell(2, 4).value() = "<>&\"'";

        special.cell(3, 1).value() = "测试🎉";
        special.cell(3, 2).value() = "  空格  ";
        special.cell(3, 3).value() = "";
        // (3,4) 不写，保持为空单元格

        // EmptySheet：空工作表，验证边界情况
        workbook.addWorksheet("EmptySheet");

        document.save();
        document.close();
    }
    std::cout << "generated: " << dataFile << std::endl;

    // 2. 生成 invalid.xlsx（纯文本内容，不是合法的 xlsx 文件）
    const std::string invalidFile = dir + "/invalid.xlsx";
    {
        std::ofstream ofs(invalidFile, std::ios::trunc);
        ofs << "this is not a valid xlsx file";
    }
    std::cout << "generated: " << invalidFile << std::endl;

    return 0;
}
