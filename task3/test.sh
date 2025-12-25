rm -rf build
mkdir -p build
cd build
mkdir -p test_data
mkdir -p test_output
cmake ..
make
./threadPoolSort test_data test_output/sorted.bin --generate-test-data
# ./threadPoolSort test_data test_output/sorted.bin