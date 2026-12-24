# 🦠 Outbreak

Salgın yayılımını ve temas takibini modelleyen **komut tabanlı simülasyon motoru**: kişilerin ev, iş ve okul gruplarındaki temas ağından bulaş riskini hesaplar, risk altındakileri öncelik sırasına göre triyaj ağacında tutar ve gün gün salgın/karantina simülasyonu yürütür.

C++11 ile, hazır ilişkisel kapsayıcılar (STL `map`, `set`, `unordered_*`, `priority_queue`) kullanmadan, tüm ağaç ve bağlı liste yapıları elle yazılarak geliştirildi.

## Veri yapıları

| Parça | Yapı |
|---|---|
| Temas ağı (`R`, `W`, `S`) | Konut, İş ve Okul hiyerarşilerini tutan 3 ayrı genel ağaç |
| Çocuk listeleri | Her grup düğümü altında sıralı tutulan tek yönlü bağlı liste (`firstChild` → `nextSibling`) |
| Artırılmış düğümler | Kök yolunda artımlı güncellenen alt ağaç sayaçları (`count`, `inf`, `freeInf`, `quarInf`) |
| Triyaj ağacı | `(risk azalan, ID artan)` sıralı, alt ağaç boyutu (`size`) tutan kendi kendini dengeleyen AVL ağacı |

## Öne çıkanlar

- **Artımlı risk hesabı:** Kişilerin sağlık veya kısıtlama durumu değiştiğinde tüm ağacı taramak yerine yalnız kök yolundaki sayaçlar güncellenir; maruziyet tek bir yukarı yürüyüşle hesaplanır.
- **Sıra istatistikli AVL (Order-Statistic Tree):** İki çocuklu silmede in-order öncül (predecessor) kullanılır; düğümlerdeki `size` bilgisiyle `RANK` ve `KTH` sorguları `O(log n)`, `TOP k` sorgusu `O(log n + k)` zamanda çalışır.
- **Karantina ve simülasyon kuralları:** Çakışan grup karantinaları (`quarantineCount`), bireysel izolasyon, çoğunluk ve kaskad kurallarıyla otomatik karantina/kaldırma ve mevcut durumu bozmadan etki ölçen `IMPACT` analizi desteklenir.
- **Bellek güvenliği:** Ağaçlar kopyalanamaz (`= delete`); düğüm adresleri yaşam döngüsü boyunca korunur ve ayrılan tüm dinamik bellek yıkıcı fonksiyonlarda sızıntısız temizlenir.

## Derleme ve çalıştırma

```bash
make                         # Windows/MinGW: mingw32-make
./bin/outbreak io/config.txt io/network.txt io/people.txt io/commands.txt \
               io/log.txt io/current_network.txt io/current_triage.txt
```

`make` yoksa: `g++ -std=c++11 *.cpp -o outbreak`

Örnek çıktılarla karşılaştırma: `make check`  
Bellek sızıntısı kontrolü (Linux, valgrind): `make mem`

## Örnek

Komut dosyası (`commands.txt`) her satırda bir işlem veya sorgu içerir:

```
INFECT ID 0
INFECT ID 8
RISK ID 1
RISK ID 3
RISK ID 9
TOP 10
RANK ID 6
IMPACT R:Ankara/Cankaya/B12
IMPACT R:Ankara/Kecioren/B2/F5
QUARANTINE GROUP R:Ankara/Cankaya/B12
IMPACT R:Ankara/Cankaya/B12
TOP 10
ADVANCE 1
TOP 10
ISOLATE_TOP 1
```

Günlük çıktısı (`log.txt`):

```
Ada infected on day 0.
Irmak infected on day 0.
Risk of Baran: 12 [R:8 W:0 S:4]
Risk of Deniz: 8 [R:3 W:5 S:0]
Risk of Jale: 10 [R:8 W:2 S:0]
Top 10: Baran:12 Cem:12 Jale:10 Hakan:9 Deniz:8 Ece:4 Fatma:3 Gokay:1
Rank of Gokay: 8
Quarantining R:Ankara/Cankaya/B12 would reduce total risk by 27.
Quarantining R:Ankara/Kecioren/B2/F5 would reduce total risk by 12.
Quarantined group R:Ankara/Cankaya/B12.
R:Ankara/Cankaya/B12 is already quarantined.
Top 10: Baran:8 Cem:8 Hakan:8 Jale:8
Day 1: recovered [] infected [] quarantined [] lifted []
Top 10: Baran:8 Cem:8 Hakan:8 Jale:8
Isolated: Baran
```

`R` konut (Residence), `W` iş (Work), `S` okul (School) ağacını; `isim:risk` ise triyaj sırasındaki kişileri ve toplam maruziyet puanlarını gösterir. Simülasyon sonunda ağın son durumu `current_network.txt`, AVL ağacının seviye sırası ise `current_triage.txt` dosyasına yazılır.
