# 🚀 TD - Türkçe Derleyici (Serhat Compiler Pro)

Selamlar! Bu proje, programlamaya yeni başlayanların veya algoritmaları kendi anadilimizde (Türkçe) mantığıyla öğrenip yazmak isteyenlerin kullanması için geliştirdiğim bir **Türkçe Derleyici (IDE)** projesidir.

C++ mantığına benzer bir yapısı var, ancak İngilizce terimler yerine tamamen Türkçe komutlar kullanıyoruz. Arkada yazdığınız Türkçe kodları C++ formatına çevirip derliyor. Kendine has bir IDE arayüzü, hata/çıktı ekranı ve dosya gezgini de içinde mevcut.

## ✨ Özellikler

- **Gelişmiş Kod Editörü:** Satır numaraları, kod renklendirmesi (syntax highlighting - neon renkler), sağda minimap (küçük harita).
- **Türkçe Sözdizimi Desteği:** `yazdir`, `eger`, `iken`, `dongu` gibi anahtar kelimelerle kodlama.
- **Otomatik Tamamlama (IntelliSense):** Kod yazarken kelimeleri otomatik önerir.
- **Sistem Paneli (Terminal):** Programın çıktısını (stdout) ve varsa hatalarını (stderr) anlık olarak "Sistem Paneli" sekmesinden takip edebilirsiniz.
- **Canlı Dosya Gezgini:** Sol panelde projedeki dosyalarınızı görüp kolayca yönetebilirsiniz.
- **Arama & Değiştirme Paneli:** Toplu olarak kod içinde kelime arama veya değiştirme.

## 📝 Komutlar ve Sözdizimi

İngilizce komutlarla neyin yer değiştirdiğini aşağıdan görebilirsiniz:

* `tamsayi` -> `int`
* `metin` -> `string`
* `yazdir` -> `cout`
* `oku` -> `cin`
* `eger` -> `if`
* `degilse` / `yoksa` -> `else`
* `dongu` -> `for`
* `iken` -> `while`
* `basla` -> `{`
* `bitir` -> `}`
* `don` -> `return`
* `ana_fonksiyon` -> `main`
* `satir_sonu` -> `endl`
* `ve` -> `<<`

**Örnek Kod:**
```cpp
tamsayi x = 5;
yazdir "Deger: " + x;

eger (x > 0) basla
    yazdir "Pozitif";
bitir
```
*(Kod sonlarına noktalı virgül (;) koymayı unutmayın)*

## 🛠️ Kurulum / Çalıştırma

Proje **Qt C++** kullanılarak geliştirildi. 
1. `untitled.pro` dosyasını Qt Creator ile açın.
2. Derleyici olarak MinGW veya uygun olan C++ derleyicinizi seçin.
3. Projeyi derleyip (Build) çalıştırın (Run).
4. Kod yazmaya ve kendi Türkçe programlarınızı yapmaya başlayın!

## 🤝 Katkıda Bulunma

Geliştirmeye çok açık bir proje. Syntax bölümüne veya IDE arayüzüne eklemeler yapmak isterseniz pull request atabilirsiniz. Fikirlerinizi veya bulduğunuz bugları "Issues" kısmında belirtmekten çekinmeyin!
