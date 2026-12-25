# جينس SSD & Battery Lab v2.0 — (C Core + Windows .exe + Ubuntu .deb)

مرحباً بك جينس (م/احمد شريف) ف عالم بتاعك

نسخة **v2.0** الكاملة المبنية بلغة **C** (أقرب لغة للنواة وعتاد الهاردات) مع:
- **طلب أعلى صلاحية تلقائياً**: Manifest `requireAdministrator` على Windows + `pkexec` / Polkit على Ubuntu/HorusOS.
- **شاشة بداية بـ 5 ثوانٍ مع عدّ تنازلي ولوجو جينس الجديد**: `مرحباً بك جينس (م/احمد شريف) ف عالم بتاعك` / `سيتم فتح عالمك خلال`.
- **محرك إعادة كتابة فائق السرعة (`16 MiB O_DIRECT / FILE_FLAG_NO_BUFFERING`)** مع قياس سرعة `MB/s` لحظي ونمط مزدوج (`0xFF -> 0x00`).
- **1134 سكربت حقيقي** مقسّمين على 12 نوع هارد (Samsung, Intel, Seagate HDD, WD/SanDisk, صيني Fake-Cap 4TB, M.2 NVMe, HDD 2.5" لابتوب, HDD 3.5" كيسة, Kingston, Crucial, ADATA/Lexar, Toshiba/Kioxia).
- **أقسام إضافية مدمجة**: فك قفل `pass`، كشف السعة الوهمية 4TB، استرجاع البيانات الحديث (`ddrescue / photorec / testdisk`)، استخراج الفيرموير وصحة HDD/SSD، بصمة محل جينس، ومختبر بطاريات اللابتوب (SMBus بديل NLBA).
- **توافق كامل مع معالجات 64-bit القديمة** (بما فيها `AMD A4-4300M`) بدون خطأ `CPU ISA level is lower than required`.

## البناء التلقائي عبر GitHub Actions
1. ارفع جميع ملفات هذا المجلد (شاملة `.github/workflows/build.yml`) إلى مستودع GitHub.
2. ادخل تبويب **Actions** وانتظر دقيقتين:
   - **Windows x64** ← `GeniusSSDLab-v2-Windows-x64.exe` (يطلب صلاحية Admin تلقائياً!)
   - **Ubuntu/Debian/HorusOS** ← `genius-ssd-lab_2.0.0_amd64.deb` (مبني على `ubuntu-22.04` و baseline `x86-64`).

## البناء المحلي السريع على Ubuntu / HorusOS
```bash
sudo apt update && sudo apt install -y build-essential gcc libgtk-3-dev pkg-config dpkg-dev binutils smartmontools hdparm nvme-cli gdisk parted fio ntfs-3g gddrescue testdisk foremost f3
chmod +x build_deb.sh scripts/*.sh scripts/matrix/*/*.sh 2>/dev/null || true
./build_deb.sh
sudo apt install --reinstall -y ./genius-ssd-lab_2.0.0_amd64.deb
sudo genius-ssd-lab
```
