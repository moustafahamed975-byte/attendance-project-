نظام حضور Innovation University - Qt6 / C++
============================================

المتطلبات
- Qt 6.x  (Widgets + SerialPort + Sql) و CMake
  أسهل طريقة: Qt Online Installer -> Qt 6.x -> MinGW أو MSVC + Qt Creator
  (تأكد إن Additional Libraries -> Qt Serial Port متعلّم عليها)

البناء بـ Qt Creator
1. File -> Open File or Project -> اختار CMakeLists.txt
2. اختار Kit -> Configure Project -> Run

البناء من سطر الأوامر
  mkdir build && cd build
  cmake .. -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64"
  cmake --build .

التشغيل
1. عدّل كود الـ ESP32 بالتعديلات الموجودة في ESP32_patch.txt وارفعه.
2. Pair للـ ESP32 (RFID_Access) من بلوتوث ويندوز، أو وصّله USB.
3. شغّل البرنامج -> اختار COM (الـ Outgoing لو بلوتوث) -> اتصال.
4. تاب "الطلاب": اضغط "اقرأ من الكارت" وقرّب الكارت، املأ البيانات، حفظ.
5. قرّب الكارت = تسجيل حضور فوري، ومرة واحدة في اليوم لكل طالب.

مكان قاعدة البيانات (SQLite)
  C:\Users\<user>\AppData\Roaming\InnovationUniversity\InnovationAttendance\attendance.db
