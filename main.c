#include <stdio.h>
#include <stdlib.h>
#define UZUNLUK 50
#define SATIR 200
/* Bir telefonun bilgileri */
typedef struct {  /* Farklı tip telefon verilerini bir arada tutmak için*/
    char marka[UZUNLUK];
    char model[UZUNLUK];
    double fiyat;
} Telefon;  /* Yapının'Telefon'adıyla çağırılması için*/

/* Fonksiyonların sonuç durumları */
typedef enum {                  /* islem sonuçlarını okunabilir isimlerle ifade eden enum */
    BASARILI,                   /* Islem hatasiz tamamlandi */
    DOSYA_HATASI,               /* Dosya acma veya erisme hatasi olustu */
    BOS_DOSYA,                  /* Dosyada gecerli telefon kaydi bulunamadi */
    BELLEK_HATASI               /* Dinamik bellek ayirma islemi basarisiz oldu */
} Durum;                        /* Enum tipinin durumlari ifade ettiğini anlatan adı*/

/* Fonksiyon prototipleri */
int satirCoz(const char *satir, Telefon *t); /*tek satırı inceleyip Telefon yapısını doldurur*/

int telefonSay(FILE *dosya);/* Dosyadaki geçerli telefon satır sayısını hesaplar */

Durum telefonlariOku(const char *dosyaAdi, Telefon **dizi, int *adet);/* Dosyadan dinamik diziye telefonlari okur */

double ortalamaHesapla(const Telefon *dizi, int adet);/* Telefon fiyatlarının ortalamasını hesaplar */

double mutlakFark(double a, double b);/* iki ondalıklı sayının mutlak farkını hesaplar */

const Telefon *enYakinBul(const Telefon *dizi, int adet, double ortalama);/* Ortalamaya en yakın fiyatlı telefonu bulur */

Durum oneriYaz(const char *dosyaAdi, const Telefon *t, double ortalama);  /* Ortalama ve önerilen telefonu dosyaya yazar */

void hataYazdir(Durum durum);/* Durum koduna karşılık gelen hata mesajını yazar */

int main(void)
{
    Telefon *telefonlar = NULL;/* Dinamik telefon dizisini tutacak işaretci */
    const Telefon *oneri;/*Önerilen telefonun adresini tutacak işaretci */
    int adet = 0;
    double ortalama;
    Durum durum;

    durum = telefonlariOku("fiyat.txt", &telefonlar, &adet); /* fiyat.txt dosyasından telefonları dinamik diziye okur */
    if (durum != BASARILI) {  /* Okuma işlemi başarısızsa: */
        hataYazdir(durum); /* Uygun hata mesajını ekrana yazar */
        return 1;/* Hata kodu ile programdan cikar */
    }

    ortalama = ortalamaHesapla(telefonlar, adet); /*telefonların ortalama fiyatını hesaplar */
    oneri = enYakinBul(telefonlar, adet, ortalama);/* Ortalamaya en yakın fiyata sahip telefonu bulur*/
    durum = oneriYaz("oneri.txt", oneri, ortalama);/* Sonucu oneri.txt dosyasına yazar*/

    free(telefonlar); /* dinamik olarak ayrılan bellekteki yeri serbest bırakır*/

    if (durum != BASARILI) { /* Yazma işlemi başarısızsa:*/
        hataYazdir(durum);/* uygun olan hata mesajını ekrana yazar */
        return 1; /* Hata kodu ile programdan çıkar */
    }

    printf("Oneri oneri.txt dosyasina yazildi.\n");/* Başarılı tamamlama mesajını ekrana yazar */
    return 0;/* programın başarıyla sonlandığını bildirir */
}

/* Satırda marka, model ve fiyat varsa 1, yoksa 0 döndüren fonksiyon */
int satirCoz(const char *satir, Telefon *t)
{
    return sscanf(satir, "%49s %49s %lf", t->marka, t->model, &t->fiyat) == 3; /* 3 alan da başarıyla okunursa 1, okunmazsa 0 döner */
}

/* Dosyadaki geçerli telefon satırlarını sayar */
int telefonSay(FILE *dosya) /* Açık dosyadaki geçerli kayıt adedini döndürür */
{
    char satir[SATIR];
    Telefon gecici;  /* satirCoz kontrolü için geçici Telefon değişkeni */
    int sayac = 0;  /* satır sayısını tutacak sayaç */

    while (fgets(satir, SATIR, dosya) != NULL) {  /* Dosya sonuna kadar satır satır okur */
        if (satirCoz(satir, &gecici)) { /* Satırı gecerli marka/model/fiyat içeriyorsa...*/
            sayac++;/*...sayaci bir arttırır */
        }
    }
    return sayac; /* Toplam geçerli telefon sayısını döndürür */
}

/* Telefonları dosyadan dinamik diziye okur */
Durum telefonlariOku(const char *dosyaAdi, Telefon **dizi, int *adet)    /* Dosyayı acar, sayar ve dinamik diziye aktarır */
{
    FILE *dosya;
    char satir[SATIR];
    int n, i = 0;  /* n: toplam geçerli kayıt, i: yazılan dizi indeksi */

    dosya = fopen(dosyaAdi, "r");  /* Dosyayı sadece okuma modunda açar */
    if (dosya == NULL) { /* Dosya açılamadıysa...*/
        return DOSYA_HATASI; /*...dosya hatası durumunu döndürür */
    }

    n = telefonSay(dosya);/* Dosyadaki geçerli telefon sayısını bulur */
    if (n == 0) { /* Geçerli kayıt yoksa... */
        fclose(dosya);/* ...açik dosyayı kapatır... */
        return BOS_DOSYA;/*...boş dosya hatası döndürür */
    }

    *dizi = (Telefon *)calloc(n, sizeof(Telefon));           /* n adet Telefon için sıfırlanmış dinamik bellek ayırır*/
    if (*dizi == NULL) {                                     /*bellek ayrılmadıysa...*/
        fclose(dosya);/*...açık dosyayı kapatır */
        return BELLEK_HATASI; /* Bellek hatası durumunu döndürür */
    }

    rewind(dosya);      /* dosyanın başına dön, ikinci geçiş için dosya okuma konumunu sıfırlar */
    while (i < n && fgets(satir, SATIR, dosya) != NULL) { /* Kapasite ve dosya sonu sınırında satır okur */
        if (satirCoz(satir, *dizi + i)) { /* Satır geçerliyse i. elemana yazar */
            i++;    /* Sonraki dizi indeksine geçer */
        }
    }

    fclose(dosya); /* Okuma bittiği için dosyayı kapatır */
    *adet = i;      /* okunan telefon sayısını bildirir */
    return BASARILI; /* Okuma işleminin başarılı olduğunu dondurur */
}

double ortalamaHesapla(const Telefon *dizi, int adet)   /* Dizideki telefon fiyatlarının ortalamasını verir */
{
    double toplam = 0;   /*Fiyatların*/
    int i;

    for (i = 0; i < adet; i++) {  /* Tüm telefonları gezer */
        toplam += dizi[i].fiyat;  /* Her telefonun fiyatını toplama ekler */
    }
    return toplam / adet; /* hesaplar ve ortalamayı döner */
}

double mutlakFark(double a, double b)  /* iki değer arasındaki uzaklığı pozitif döndürür */
{
    return (a > b) ? a - b : b - a; /* büyük sayıdan küçük sayıyı çıkarır */
}

/* Fiyatı ortalamaya en yakın telefonun adresini döndürür */
const Telefon *enYakinBul(const Telefon *dizi, int adet, double ortalama) /* Ortalama fiyata en yakın telefonu seçer */
{
    const Telefon *enYakin = dizi;  /* önce ilk telefonu en yakın kabul eder */
    int i;
    for (i = 1; i < adet; i++) {  /* ikinci elemandan itibaren kalanları karşılaştırarak kontrol eder */
        if (mutlakFark(dizi[i].fiyat, ortalama) < mutlakFark(enYakin->fiyat, ortalama)) { /* şu anki eleman ve en son kontrol edilmiş elemanın kıyaslanması*/
            enYakin = &dizi[i]; /* Yeni en yakın telefonun adresini günceller */
        }
    }
    return enYakin;   /* En yakın telefonun işaretcisini döndürür */
}

Durum oneriYaz(const char *dosyaAdi, const Telefon *t, double ortalama)  /* öneri raporunu hedef dosyaya yazar */
{
    FILE *dosya = fopen(dosyaAdi, "w");  /* Hedef dosyayı yazma modunda açar (varsa üzerine yazar) */

    if (dosya == NULL) {  /* Dosya açılmadıysa... */
        return DOSYA_HATASI;   /*...dosya hatası döndürür */
    }

    fprintf(dosya, "Ortalama: %.2f\n", ortalama);               /* Hesaplanan ortalamayı iki ondalıkla yazar */
    fprintf(dosya, "önerdiğimiz cep\ntelefonu:\n");             /* Başlık metnini iki satır halinde yazar */
    fprintf(dosya, "%s %s\n", t->marka, t->model);              /* önerilen telefonun marka ve modelini yazar */
    fprintf(dosya, "( %.2f TL )\n", t->fiyat);                  /* önerilen telefonun fiyatını parantez içinde yazar */

    fclose(dosya); /* dosyayı kapatır */
    return BASARILI;
}

void hataYazdir(Durum durum) /* Durum koduna göre kullanıcıya hata mesajı yazar */
{
    switch (durum) { /* gelen Durum değerini ihtimallere göre inceler */
    case DOSYA_HATASI:
        printf("Hata: Dosya acilamadi!\n");
        break;
    case BOS_DOSYA:
        printf("Hata: Dosyada telefon bilgisi yok!\n");
        break;
    case BELLEK_HATASI:
        printf("Hata: Bellek ayrilamadi!\n");
        break;
    default:  /* düşünmediğimiz olası durumlarda...*/
        break; /*...işlem yapmadan çıkar */
    }
}