# Ovmi

**Ovmi**, arka planda QEMU, VirtualBox veya VMware çalıştırmaya dayanmayan; kendi sanal makine motorunu geliştirmeyi hedefleyen bağımsız bir masaüstü sanallaştırma projesidir.

> **Geliştirme durumu:** Proje başlangıç aşamasındadır. Henüz çalışan bir sanallaştırma motoru veya ISO başlatma desteği sunulmamaktadır.

## Hedefler

- x86-64 bilgisayarlar için kendi sanallaştırma ve emülasyon altyapısını geliştirmek.
- İlk aşamada yazılımsal CPU emülasyonu ve temel sanal donanım bileşenleri oluşturmak.
- İlerleyen aşamalarda uygun donanımlarda Intel VT-x / AMD-V hızlandırmasını araştırmak.
- Sanal makineleri, diskleri ve aygıtları Ovmi'nin kendi bileşenleriyle yönetmek.
- Eski bilgisayarlarda da çalışabilecek ölçülü kaynak kullanımı hedeflemek.

## Hedef Windows sürümleri

İlk masaüstü uygulaması için Windows 7 SP1 (64-bit) – Windows 11 (64-bit) aralığı hedeflenmektedir. Bu, tüm sürümlerin şu anda test edildiği veya çalıştığının garanti edildiği anlamına gelmez. Uyumluluk her Windows sürümünde ayrı ayrı doğrulanacaktır.

Başlangıçta donanım hızlandırması zorunlu olmayacaktır. Yazılımsal emülasyon temel geliştirme yolu olacaktır; performans ve konuk işletim sistemi desteği test sonuçlarına göre belirlenecektir.

## Planlanan bileşenler

- **Ovmi Manager:** Sanal makineleri oluşturma ve yönetme arayüzü.
- **Ovmi Core:** Makine yaşam döngüsü ve bileşen koordinasyonu.
- **Ovmi CPU:** x86-64 yazılımsal komut yürütme altyapısı.
- **Ovmi Memory:** Sanal bellek ve adres alanı yönetimi.
- **Ovmi Storage:** Sanal disk altyapısı.
- **Ovmi Devices:** Ekran, klavye, fare ve diğer sanal aygıtlar.

Bunlar planlanan modüllerdir; henüz tamamlanmış özellikler değildir.

## Yol haritası

- [ ] Derleme altyapısı ve temel proje iskeleti.
- [ ] Günlükleme, hata raporlama ve otomatik test altyapısı.
- [ ] x86-64 CPU için ilk yazılımsal komut yürütme prototipi.
- [ ] Bellek adresleme ve sanal RAM yönetimi.
- [ ] Temel sanal aygıt modeli.
- [ ] Önyükleme zinciri ve ISO'dan başlatma prototipi.
- [ ] Sanal disk ve makine yapılandırma biçimi.
- [ ] Masaüstü yöneticisinin motorla bütünleştirilmesi.
- [ ] Windows sürümleri ve farklı donanımlarda uyumluluk testleri.

## Geliştirme ilkeleri

1. Sanallaştırma motoru Ovmi projesinin kendi kodundan oluşacaktır.
2. Harici bir sanallaştırma uygulaması arka planda çalıştırılmayacaktır.
3. Tamamlanmamış özellikler destekleniyor gibi gösterilmeyecektir.
4. CPU, bellek, depolama, aygıtlar ve arayüz modüler geliştirilecektir.
5. Uyumluluk iddiaları gerçek test sonuçlarına dayanacaktır.

## Lisans

MIT lisansı. Ayrıntılar için [LICENSE](LICENSE) dosyasına bakın.
