#pragma once
namespace KplLessons {
inline const char* names[]={"Полый профиль","Двигатель V16","Корпус подлодки","Пара и ряд"};
inline const char* examples[]={
R"(# Задача 1. Увеличьте толщину стенок с 5 до 8 мм
part "Профиль 120" {
  material aluminum
  geometry {
    block(width: 120, height: 80, length: 240,
          wall: 5, hollow: true)
    subtract cylinder(axis: X, width: 32, length: 160,
                      x: 0, y: 0, z: 40)
  }
})",
R"(# Задача 2. Сравните мощность при двух значениях наддува
part "Шторм V16" {
  material aluminum
  geometry {
    engine(cylinders: 16, layout: V,
           bore: 118, stroke: 108, compression: 10.4,
           rpm: 7800, boost: 1.80)
  }
})",
R"(# Задача 3. Измените длину корпуса в миллиметрах
part "Корпус Наутилус" {
  material aluminum
  geometry {
    cylinder(width: 1500, length: 5400,
             wall: 18, hollow: true)
  }
  module hull
  tune 100
})",
R"(# Задача 4. Замените count 2 на 4
part "Парные опоры" {
  let w = 120
  material aluminum
  geometry {
    block(width: w, height: w / 2, length: w * 2)
  }
  place(count: 2, axis: X, step: w * 4,
        x: 0, y: 120, z: 0)
})"
};
inline const char* steps[][5]={
 {"Нажмите «Открыть в коде».","Измените wall с 5 на 8.","Масса профиля вырастет.","subtract вычитает цилиндр.","Для сдвига отверстия измените z."},
 {"Откройте код двигателя.","Поменяйте boost с 1.80 на 2.20.","Сравните кВт и момент в Н·м.","«Заменить ДВС» сменит первый","бензиновый двигатель сборки."},
 {"Смените length с 5400 на 5600.","Модуль hull задаёт плавучесть.","Откройте «Транспорт» в коллекции.","Выберите «Наутилус» и нажмите","«Открыть» для готового погружения."},
 {"Откройте код на пустой сборке.","Под кодом у w выберите ×10 и +.","count задаёт число, step — шаг.","x, y, z смещают всю группу.","«Установить» → «Отмена»."}
};
}
