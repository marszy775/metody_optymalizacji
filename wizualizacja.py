import matplotlib.pyplot as plt
import os
import glob

# --- USTAWIENIA GENEROWANIA OBRAZÓW ---
# Zmień tę wartość, aby dostosować rozdzielczość (wagę i wymiary pikselowe) plików PNG.
# 100-150: Optymalne do wklejania w dokumenty (Word/Google Docs).
# 300: Wysoka jakość, dobra do druku, ale tworzy bardzo duże pliki.
IMAGE_DPI = 150
# --------------------------------------

def load_instance(filepath):
    """Wczytuje współrzędne wierzchołków z pliku instancji (z folderu data/)."""
    coords = {}
    try:
        with open(filepath, 'r') as f:
            for i, line in enumerate(f):
                line = line.strip()
                if not line: continue
                # Obsługa różnych separatorów
                parts = line.replace(',', ';').split(';')
                if len(parts) >= 2:
                    coords[i] = (int(parts[0]), int(parts[1]))
    except FileNotFoundError:
        print(f"Błąd: Nie znaleziono pliku instancji {filepath}")
    return coords

def load_route(filepath):
    """Wczytuje kolejność odwiedzania wierzchołków z pliku trasy (z folderu results/)."""
    try:
        with open(filepath, 'r') as f:
            content = f.read().strip()
            if content:
                return [int(x) for x in content.split(',')]
    except FileNotFoundError:
        print(f"Błąd: Nie znaleziono pliku trasy {filepath}")
    return []

def plot_route(coords, route, title, output_filepath):
    """Rysuje trasę i zapisuje ją do pliku PNG."""
    if not route or not coords:
        return

    x_route = [coords[node][0] for node in route]
    y_route = [coords[node][1] for node in route]
    
    # Domknięcie cyklu (powrót do startu)
    x_route.append(coords[route[0]][0])
    y_route.append(coords[route[0]][1])

    # Wszystkie punkty instancji (szare tło)
    x_all = [coords[n][0] for n in coords]
    y_all = [coords[n][1] for n in coords]

    plt.figure(figsize=(10, 8))
    
    # Rysowanie punktów
    plt.scatter(x_all, y_all, c='lightgray', s=30, zorder=1, label='Węzły poza trasą')
    plt.scatter(x_route, y_route, c='red', s=50, zorder=3, label='Węzły w trasie')
    
    # Rysowanie linii trasy
    plt.plot(x_route, y_route, c='blue', linewidth=2, zorder=2, alpha=0.7)
    
    # UWAGA: Usunięto pętlę dodającą podpisy węzłów (plt.text), aby uniknąć bałaganu
    # i przyspieszyć generowanie wykresu dla dużych instancji.

    plt.title(title, fontsize=14, pad=15)
    plt.xlabel('X')
    plt.ylabel('Y')
    plt.grid(True, linestyle='--', alpha=0.3)
    plt.legend()
    
    # Zapis z użyciem łatwo edytowalnej zmiennej IMAGE_DPI
    plt.savefig(output_filepath, dpi=IMAGE_DPI, bbox_inches='tight')
    plt.close()
    print(f"Wygenerowano wykres: {output_filepath}")

def main():
    # Upewniamy się, że foldery istnieją
    if not os.path.exists('data'):
        print("Błąd: Brak folderu 'data' z instancjami.")
        return
    if not os.path.exists('results'):
        print("Błąd: Brak folderu 'results'. Uruchom najpierw program w C++.")
        return

    # Skanowanie wszystkich plików z trasami w folderze results/
    route_files = glob.glob('results/route_*.csv')
    
    if not route_files:
        print("Nie znaleziono plików z trasami w folderze 'results/'.")
        return

    for route_path in route_files:
        # Wyciągamy nazwę pliku, np. "route_A_Rand.csv"
        filename = os.path.basename(route_path)
        
        # Ustalamy, czy to instancja A czy B na podstawie nazwy pliku
        if '_A_' in filename:
            inst_path = 'data/TSPA.csv'
        elif '_B_' in filename:
            inst_path = 'data/TSPB.csv'
        else:
            print(f"Pomijam nierozpoznany plik: {filename}")
            continue

        coords = load_instance(inst_path)
        route = load_route(route_path)

        # Generowanie tytułu i ścieżki wyjściowej PNG
        plot_title = f"Wizualizacja: {filename.replace('.csv', '').replace('route_', '')}"
        png_path = route_path.replace('.csv', '.png')

        plot_route(coords, route, plot_title, png_path)

if __name__ == "__main__":
    main()