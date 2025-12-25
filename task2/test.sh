rm -rf build
mkdir -p build
cd build
cmake ..
make

# 创建测试目录
mkdir -p testdir

# 在目录中创建文件
touch testdir/file1
touch testdir/file2

# 创建符号链接
ln -s testdir/file1 link_to_file1

# 创建空文件
touch emptyfile

# 创建只读文件
touch readonlyfile
chmod 444 readonlyfile

# 创建子目录
mkdir -p testdir/subdir

echo "测试当前目录："
./fileMeta

echo "测试指定目录："
./fileMeta /home/cluster/YP/LinuxCourse/task2

echo "测试单个文件："
touch testfile
./fileMeta testfile

echo "测试符号链接："
ln -s testfile linkfile
./fileMeta linkfile

echo "测试不存在文件："
./fileMeta not_exist_file

echo "测试多个参数："
./fileMeta testfile linkfile /home/cluster/YP/LinuxCourse/task2 not_exist_file