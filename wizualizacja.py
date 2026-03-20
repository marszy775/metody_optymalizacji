import matplotlib.pyplot as plt
import csv
import os

def wczytaj_instancje(nazwa_pliku):
    """Wczytuje współrzędne X i Y z pliku CSV instancji."""
    wsp_x = []
    wsp_y = []
    
    with open(nazwa_pliku, 'r') as plik:
        pierwsza_linia = plik.readline()
        separator = ';' if ';' in pierwsza_linia else ','
        plik.seek(0)
        
        czytnik = csv.reader(plik, delimiter=separator)
        for wiersz in czytnik:
            if not wiersz or wiersz[0].strip() == '':
                continue
            try:
                x = float(wiersz[0])
                y = float(wiersz[1])
                wsp_x.append(x)
                wsp_y.append(y)
            except ValueError:
                pass
                
    return wsp_x, wsp_y

def wizualizuj_trase(wsp_x, wsp_y, cykl, tytul, sciezka_zapisu):
    """Rysuje ścieżkę i zapisuje ją do pliku."""
    if not cykl:
        print(f"Brak cyklu dla: {tytul}")
        return

    plt.figure(figsize=(10, 8))
    
    plt.scatter(wsp_x, wsp_y, c='lightgray', s=30, label='Odrzucone wierzchołki')
    
    cykl.append(cykl[0]) 
    cykl_x = [wsp_x[i] for i in cykl]
    cykl_y = [wsp_y[i] for i in cykl]
    
    plt.plot(cykl_x, cykl_y, c='black', linestyle='-', linewidth=1.5, zorder=1)
    plt.scatter(cykl_x, cykl_y, c='blue', s=50, zorder=2, label='Odwiedzone wierzchołki')
    plt.scatter(cykl_x[0], cykl_y[0], c='red', s=80, zorder=3, label='Start')
    
    plt.title(tytul, fontsize=14)
    plt.legend()
    plt.grid(True, linestyle='--', alpha=0.5)
    plt.axis('equal')
    
    plt.tight_layout()
    
    plt.savefig(sciezka_zapisu, dpi=300, bbox_inches='tight')
    plt.close()
    print(f"Zapisano: {sciezka_zapisu}")

def wczytaj_i_rysuj_wyniki(plik_wynikow, plik_instancji_a, plik_instancji_b, folder_wyjsciowy):
    os.makedirs(folder_wyjsciowy, exist_ok=True)
    
    wsp_x_A, wsp_y_A = wczytaj_instancje(plik_instancji_a)
    wsp_x_B, wsp_y_B = wczytaj_instancje(plik_instancji_b)
    
    czytamy_cykle = False
    
    with open(plik_wynikow, 'r') as plik:
        czytnik = csv.reader(plik, delimiter=';')
        
        for wiersz in czytnik:
            if not wiersz: continue
            
            if "NAJLEPSZE CYKLE" in wiersz[0]:
                czytamy_cykle = True
                continue
                
            if czytamy_cykle and len(wiersz) >= 3:
                algorytm = wiersz[0].strip()
                if algorytm == "Algorytm": continue
                
                nazwa_alg = algorytm.replace(' ', '_')
                
                str_cykl_A = wiersz[1].strip()
                str_cykl_B = wiersz[2].strip()
                
                if str_cykl_A:
                    cykl_A = [int(x) for x in str_cykl_A.split(',')]
                    sciezka_A = os.path.join(folder_wyjsciowy, f"{nazwa_alg}_TSPA.png")
                    wizualizuj_trase(wsp_x_A, wsp_y_A, cykl_A, f"{algorytm} - TSPA", sciezka_A)
                    
                if str_cykl_B:
                    cykl_B = [int(x) for x in str_cykl_B.split(',')]
                    sciezka_B = os.path.join(folder_wyjsciowy, f"{nazwa_alg}_TSPB.png")
                    wizualizuj_trase(wsp_x_B, wsp_y_B, cykl_B, f"{algorytm} - TSPB", sciezka_B)

if __name__ == "__main__":
    PLIK_WYNIKOW = "wyniki_eksperymentow.csv"
    PLIK_INSTANCJI_A = "TSPA.csv"
    PLIK_INSTANCJI_B = "TSPB.csv"
    FOLDER_NA_WYKRESY = "wykresy_wizualizacje"
    
    print("Rozpoczynam generowanie i zapisywanie wizualizacji...")
    try:
        wczytaj_i_rysuj_wyniki(PLIK_WYNIKOW, PLIK_INSTANCJI_A, PLIK_INSTANCJI_B, FOLDER_NA_WYKRESY)
        print("\nWszystkie wykresy zostały pomyślnie wygenerowane i zapisane w folderze:", FOLDER_NA_WYKRESY)
    except FileNotFoundError as e:
        print(f"Błąd: Nie znaleziono pliku. Upewnij się, że pliki CSV są w tym samym folderze. Detale: {e}")