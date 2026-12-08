# Моделирование трехмерных сцен и виртуальная реальность

## ЛР4. Формирование изображения трехмерной поверхности

Вариант 4: C++, модели отражения Ламберта, Фонга-Блинна и Орена-Найара, вывод в .bmp.

Программа читает карту глубины, строит трехмерную оболочку, экспортирует её в файл
(AMF, PLY, STL или OBJ), формирует изображение объекта с освещением по выбранной модели
отражения в файл .bmp и показывает оболочку в окне OpenGL. Все параметры задаются
в файле конфигурации JSON (каталог `configs`).

Сборка (macOS):

    clang++ -std=c++17 -O2 src/*.cpp -o depthmap2mesh -framework OpenGL -framework GLUT -Wno-deprecated-declarations

Запуск:

    ./depthmap2mesh configs/config_lambert.json
    ./depthmap2mesh configs/config_blinn_phong.json
    ./depthmap2mesh configs/config_oren_nayar.json
    ./depthmap2mesh configs/config_test.json      (тестовая карта со сферой)

Результаты записываются в каталог `out`.

Управление окном: ЛКМ - вращение, ПКМ и колесо - масштаб, W - каркас, T - вид сверху,
O - проекция, M - оболочка из карты глубины / из выходного файла, Esc - выход.
