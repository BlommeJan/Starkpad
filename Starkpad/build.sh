echo -e "\033[1;36m[INFO]\033[0m Moving to project directory..."
cd /home/arduino/Starkpad/lv_port_linux || { echo -e "\033[1;31m[ERROR]\033[0m Failed to change directory!"; exit 1; }

echo -e "\033[1;36m[INFO]\033[0m Cleaning previous build artifacts..."
rm -rf build-sdl/
if [ $? -eq 0 ]; then
    echo -e "\033[1;32m[SUCCESS]\033[0m Old build removed!"
else
    echo -e "\033[1;33m[WARN]\033[0m No old build to remove, continuing..."
fi

echo -e "\033[1;36m[INFO]\033[0m Configuring project with CMake (SDL config)..."
cmake -B build-sdl -DCONFIG=sdl
if [ $? -ne 0 ]; then
    echo -e "\033[1;31m[ERROR]\033[0m CMake configuration failed!"
    exit 1
fi

echo -e "\033[1;36m[INFO]\033[0m Building the project (parallel jobs: 4)..."
cmake --build build-sdl -j4
if [ $? -ne 0 ]; then
    echo -e "\033[1;31m[ERROR]\033[0m Build failed! Please check the errors above."
    exit 1
fi

echo -e "\n\033[1;42m 🎉 Built successfully! 🎉 \033[0m $(date '+%H:%M:%S')\n"