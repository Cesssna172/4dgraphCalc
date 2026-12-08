#!/usr/bin/env python3
"""
Скрипт для автоматического создания CMakeLists.txt файла
"""

import os
import argparse

def create_cmake_file(project_name, language="CXX", version="3.16", 
                     sources=None, include_dirs=None, libraries=None,
                     output_file="CMakeLists.txt", executable_name=None):
    """
    Создает CMakeLists.txt файл с заданными параметрами
    
    Args:
        project_name: Имя проекта
        language: Язык программирования (C или CXX)
        version: Минимальная версия CMake
        sources: Список исходных файлов
        include_dirs: Список директорий с заголовочными файлами
        libraries: Список библиотек для линковки
        output_file: Имя выходного файла
        executable_name: Имя исполняемого файла (если None, используется project_name)
    """
    
    if sources is None:
        sources = ["main.cpp"]
    if include_dirs is None:
        include_dirs = ["."]
    if libraries is None:
        libraries = []
    
    if executable_name is None:
        executable_name = project_name
    
    cmake_content = f"""# Автоматически сгенерированный CMake файл
cmake_minimum_required(VERSION {version})

# Настройка проекта
project({project_name} {language})

# Настройка стандарта C++
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Исходные файлы
set(SOURCES
{chr(10).join(f'    {src}' for src in sources)}
)

# Директории с заголовочными файлами
include_directories(
{chr(10).join(f'    {dir}' for dir in include_dirs)}
)

# Создание исполняемого файла
add_executable({executable_name} ${{SOURCES}})

# Библиотеки для линковки
target_link_libraries({executable_name}
{chr(10).join(f'    {lib}' for lib in libraries)}
)

# Дополнительные настройки (опционально)
# set(CMAKE_BUILD_TYPE Debug)
# add_compile_options(-Wall -Wextra -pedantic)
"""
    
    with open(output_file, 'w', encoding='utf-8') as f:
        f.write(cmake_content)
    
    print(f"CMake файл создан: {output_file}")
    return cmake_content

def auto_discover_sources(directory="."):
    """Автоматически находит исходные файлы в директории"""
    cpp_extensions = ('.cpp', '.cc', '.cxx', '.c')
    sources = []
    
    for root, dirs, files in os.walk(directory):
        for file in files:
            if file.endswith(cpp_extensions):
                rel_path = os.path.relpath(os.path.join(root, file), directory)
                sources.append(rel_path)
    
    return sources

def main():
    parser = argparse.ArgumentParser(description='Создание CMakeLists.txt файла')
    parser.add_argument('project_name', help='Имя проекта')
    parser.add_argument('--language', choices=['C', 'CXX'], default='CXX', 
                       help='Язык программирования')
    parser.add_argument('--version', default='3.16', help='Минимальная версия CMake')
    parser.add_argument('--sources', nargs='+', help='Исходные файлы')
    parser.add_argument('--include-dirs', nargs='+', help='Директории с заголовками')
    parser.add_argument('--libraries', nargs='+', help='Библиотеки для линковки')
    parser.add_argument('--output', default='CMakeLists.txt', help='Выходной файл')
    parser.add_argument('--executable', help='Имя исполняемого файла')
    parser.add_argument('--auto-discover', action='store_true', 
                       help='Автоматически найти исходные файлы')
    
    args = parser.parse_args()
    
    # Автоматическое обнаружение исходных файлов
    if args.auto_discover and not args.sources:
        sources = auto_discover_sources()
        if not sources:
            print("Предупреждение: исходные файлы не найдены")
            sources = ["main.cpp"]
        args.sources = sources
    
    create_cmake_file(
        project_name=args.project_name,
        language=args.language,
        version=args.version,
        sources=args.sources,
        include_dirs=args.include_dirs,
        libraries=args.libraries,
        output_file=args.output,
        executable_name=args.executable
    )

# Пример использования без аргументов командной строки
def create_example_cmake():
    """Пример создания простого CMake файла"""
    example_content = create_cmake_file(
        project_name="MyProject",
        sources=["main.cpp", "src/utils.cpp", "src/calculator.cpp"],
        include_dirs=[".", "include", "src"],
        libraries=["pthread", "m"],
        executable_name="myapp"
    )
    print("\nПример созданного CMake файла:")
    print(example_content)

if __name__ == "__main__":
    # Если скрипт запущен без аргументов, создаем пример
    import sys
    if len(sys.argv) == 1:
        print("Создание примера CMake файла...")
        create_example_cmake()
    else:
        main()