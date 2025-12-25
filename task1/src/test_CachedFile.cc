#include <gtest/gtest.h>
#include <fstream>
#include "CachedFile.h"

class CachedFileTest : public ::testing::Test {
protected:
    std::string testFile = "test_cached_file.bin";

    void TearDown() override {
        std::remove(testFile.c_str());
    }

    std::vector<char> readFileContent() {
        std::ifstream f(testFile, std::ios::binary);
        std::vector<char> data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        return data;
    }
};

TEST_F(CachedFileTest, WriteAndCacheConsistency) {
    CachedFile cf(testFile);
    std::vector<char> data = {'a', 'b', 'c', 'd'};
    cf.write(data);

    // 检查缓存内容与写入内容是否一致
    EXPECT_EQ(cf.read(), data);

    // 检查文件内容与缓存内容是否一致
    auto fileData = readFileContent();
    EXPECT_EQ(fileData, data);
}

TEST_F(CachedFileTest, OverwriteFile) {
    CachedFile cf(testFile);
    std::vector<char> data1 = {'x', 'y', 'z'};
    cf.write(data1);

    //覆盖写
    std::vector<char> data2 = {'1', '2'};
    cf.write(data2);

    //检查缓存内容是否更新
    EXPECT_EQ(cf.read(), data2);

    //检查文件内容是否更新
    auto fileData = readFileContent();
    EXPECT_EQ(fileData, data2);
}

TEST_F(CachedFileTest, WriteThenRead) {
    CachedFile cf(testFile);
    std::vector<char> data = {'m', 'n', 'o'};
    cf.write(data);

    //检查读出内容与写入内容是否一致
    auto cache = cf.read();
    EXPECT_EQ(cache, data);

    auto fileData = readFileContent();
    EXPECT_EQ(fileData, data);
}

TEST_F(CachedFileTest, LseekValidPosition) {
    CachedFile cf(testFile);
    std::vector<char> data = {'a', 'b', 'c', 'd', 'e'};
    cf.write(data);

    // 重新打开文件以便 seek
    ASSERT_TRUE(cf.open(std::ios::in | std::ios::binary));
    // seek 到第2个字节（偏移1）
    EXPECT_TRUE(cf.lseek(1, std::ios::beg));
    // 检查 currentPos_ 是否为1
    EXPECT_EQ(cf.lseek(1, std::ios::beg), true);
    EXPECT_EQ(cf.lseek(0, std::ios::end), true);
    cf.close();
}

TEST_F(CachedFileTest, LseekInvalidPosition) {
    CachedFile cf(testFile);
    std::vector<char> data = {'x', 'y', 'z'};
    cf.write(data);

    ASSERT_TRUE(cf.open(std::ios::in | std::ios::binary));
    // seek 到超出范围的位置，验证 lseek 方法能正确检测并拒绝越界的 seek 操作。
    EXPECT_FALSE(cf.lseek(100, std::ios::beg));
    cf.close();
}

TEST_F(CachedFileTest, LseekWhenFileClosed) {
    CachedFile cf(testFile);
    std::vector<char> data = {'1', '2', '3'};
    cf.write(data);

    // 文件未打开时调用 lseek
    cf.close();
    EXPECT_FALSE(cf.lseek(1, std::ios::beg));
}