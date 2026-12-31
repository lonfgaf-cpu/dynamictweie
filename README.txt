Mã nguồn DynaFake (module "dyna", cờ build W12_M_DYNA) — tách riêng từ Tweak.m dùng chung của Wave12.

Cách tách:
- Tweak.m gốc (5582 dòng) được 10 tweak dùng chung qua các khối #ifdef W12_M_<TÊN>, phần code nền
  (UI dùng chung, class dùng chung...) chiếm phần lớn và không nằm trong khối #ifdef nào.
- Mình chạy 1 script tự động: giữ nguyên toàn bộ code nền dùng chung + chỉ các khối #ifdef W12_M_DYNA,
  xoá hẳn các khối chỉ dành cho morph26/wave/home26/box26/wall26/siri27/tab/cc27/unlockcode.
- Có 1 chỗ ngoại lệ: dòng "#include "Home26.inc"" trong file gốc không nằm trong #ifdef nào (có vẻ là sơ sót
  của bản gốc) nên vô tình bị biên dịch vào mọi module. Mình đã rà lại (grep toàn bộ "H26") và xác nhận
  DynaFake không gọi tới bất kỳ hàm/biến nào của Home26.inc, nên mình bỏ hẳn file đó ra khỏi bản này
  (có ghi chú ngay tại chỗ bị bỏ trong DynaFake.m) để đúng yêu cầu "không dính líu tới cái khác".

Kèm theo:
- W12Rim.h, W12L.h: 2 header dùng chung (định nghĩa helper/hằng số, không chứa logic riêng tweak nào khác) —
  cần để đọc hiểu / biên dịch DynaFake.m.

Không kèm theo (ngoài phạm vi "mã nguồn dynafake" bạn hỏi, nói để bạn biết):
- wave12prefs/W12Prefs.m: file giao diện Cài đặt cũng dùng chung kiểu tương tự, trong đó có phần giao diện
  Cài đặt riêng cho DynaFake xen lẫn các tweak khác. Nếu cần bạn nói mình tách nốt phần này.
- Makefile / control / tools/buildmod.sh: phần build/đóng gói, không phải "mã nguồn" theo nghĩa logic tweak.

Lưu ý: trong phiên làm việc này không còn SDK iOS để build thử lại, nên bản tách này CHƯA được biên dịch
kiểm chứng trực tiếp (chỉ kiểm tra cân bằng ngoặc {}/() khớp với bản gốc, và không còn #ifdef/#endif nào bị lẻ).

== Bản 2.0 ==
Quay màn hình: một nút dừng, iOS tự lưu video vào Ảnh.
Build .deb không cần máy tính cài Theos: tạo repo GitHub, tải TOÀN BỘ thư mục này lên (gồm cả .github/),
mở tab Actions -> "build deb" -> Run workflow -> tải file DynaFake-deb.
Trước khi cài: tắt/gỡ file dylib DynaFake cũ để không nạp 2 lần. Sau khi cài: respring và tắt hẳn Đồng hồ, Ghi âm, Bản đồ rồi mở lại.
Log: /var/mobile/Library/Logs/Wave12.log
CHƯA biên dịch và CHƯA chạy thử trên máy.
