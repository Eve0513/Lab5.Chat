#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <ctime>
#include <stdexcept>

using namespace std;

// ===================== STRUCTURI =====================
struct Mesaj {
    string expeditorNume;
    string continut;
    string timestamp;
};

struct Conversatie {
    int idDestinatar;
    vector<Mesaj> mesaje;
};

// ===================== CLASA UTILIZATOR =====================
class Utilizator {
public:
    int id;
    string nume;
    vector<Conversatie> conversatii;

    Utilizator(int i, string n) : id(i), nume(n) {}

    // Funcții cerute de cerință 1
    Conversatie* gasesteConversatie(int idDest);
    void creareConversatie(int idDestinatar);
    void adaugaMesaj(int idDestinatar, string mesaj);
    void vizualizeazaConversatie(int idDestinatar);
    void stergeCont();
};

// ===================== VARIABILE GLOBALE (pentru persistență) =====================
vector<Utilizator*> utilizatori;
Utilizator* currentUser = nullptr;
string filename = "utilizatori.txt";

// ===================== PROTOTIPURI =====================
void saveData();
void loadData();
Utilizator* gasesteUtilizator(int id);
void inregistreazaUtilizator();
void autentificaUtilizator();

// ===================== MAIN =====================
int main() {
    loadData();   // încărcăm datele la pornire

    int choice;
    do {
        cout << "\n=== SISTEM CHAT ===\n";
        cout << "1. Inregistrare utilizator\n";
        cout << "2. Autentificare utilizator\n";
        if (currentUser) {
            cout << "3. Creare conversatie\n";
            cout << "4. Trimitere mesaj\n";
            cout << "5. Vizualizare conversatie\n";
            cout << "6. Stergere cont\n";
            cout << "7. Deconectare\n";
        }
        cout << "0. Iesire\n";
        cout << "Alege optiunea: ";
        cin >> choice;
        cin.ignore();   // curăță buffer-ul după cin >>

        try {
            if (choice == 1) inregistreazaUtilizator();
            else if (choice == 2) autentificaUtilizator();
            else if (choice == 3 && currentUser) {
                int idD; cout << "ID destinatar: "; cin >> idD; cin.ignore();
                currentUser->creareConversatie(idD);
            }
            else if (choice == 4 && currentUser) {
                int idD; string msg;
                cout << "ID destinatar: "; cin >> idD; cin.ignore();
                cout << "Mesaj: "; getline(cin, msg);
                currentUser->adaugaMesaj(idD, msg);
            }
            else if (choice == 5 && currentUser) {
                int idD; cout << "ID conversatie (destinatar): "; cin >> idD; cin.ignore();
                currentUser->vizualizeazaConversatie(idD);
            }
            else if (choice == 6 && currentUser) {
                currentUser->stergeCont();
            }
            else if (choice == 7 && currentUser) {
                currentUser = nullptr;
                cout << "Deconectat cu succes!\n";
            }
            else if (choice == 0) cout << "La revedere!\n";
            else cout << "Optiune invalida sau trebuie sa te autentifici!\n";
        }
        catch (const invalid_argument& e) {
            cout << "EROARE: " << e.what() << endl;
        }
    } while (choice != 0);

    // curățare memorie
    for (auto u : utilizatori) delete u;
    return 0;
}

// ===================== IMPLEMENTĂRI =====================
Conversatie* Utilizator::gasesteConversatie(int idDest) {
    for (auto& conv : conversatii) {
        if (conv.idDestinatar == idDest) return &conv;
    }
    return nullptr;
}

void Utilizator::creareConversatie(int idDestinatar) {
    if (idDestinatar == id) throw invalid_argument("Nu poti crea conversatie cu tine insuti!");
    if (gasesteConversatie(idDestinatar)) {
        cout << "Conversatia exista deja!\n";
        return;
    }
    Utilizator* other = gasesteUtilizator(idDestinatar);
    if (!other) throw invalid_argument("Utilizatorul nu exista!");

    Conversatie c; c.idDestinatar = idDestinatar;
    conversatii.push_back(c);

    // creăm și la celălalt utilizator (ca să fie vizibilă ambele părți)
    Conversatie c2; c2.idDestinatar = id;
    other->conversatii.push_back(c2);

    cout << "Conversatie creata cu succes!\n";
    saveData();
}

void Utilizator::adaugaMesaj(int idDestinatar, string mesaj) {
    if (mesaj.empty()) throw invalid_argument("Mesajul nu poate fi gol!");

    Conversatie* conv = gasesteConversatie(idDestinatar);
    if (!conv) {
        creareConversatie(idDestinatar);
        conv = gasesteConversatie(idDestinatar);
    }

    // timestamp
    time_t now = time(0);
    tm* ltm = localtime(&now);
    char buffer[80];
    strftime(buffer, 80, "%d-%m-%Y %H:%M:%S", ltm);

    Mesaj m;
    m.expeditorNume = nume;
    m.continut = mesaj;
    m.timestamp = buffer;

    conv->mesaje.push_back(m);

    // adăugăm și la celălalt utilizator
    Utilizator* other = gasesteUtilizator(idDestinatar);
    if (other) {
        Conversatie* convO = other->gasesteConversatie(id);
        if (convO) convO->mesaje.push_back(m);
    }

    cout << "Mesaj trimis cu succes!\n";
    saveData();
}

void Utilizator::vizualizeazaConversatie(int idDestinatar) {
    Conversatie* conv = gasesteConversatie(idDestinatar);
    if (!conv) {
        cout << "Nu exista conversatie cu acest utilizator!\n";
        return;
    }
    cout << "=== Conversatie cu ID " << idDestinatar << " ===\n";
    for (const auto& msg : conv->mesaje) {
        cout << msg.expeditorNume << " [" << msg.timestamp << "]: " << msg.continut << endl;
    }
}

void Utilizator::stergeCont() {
    // ștergem referințele din ceilalți utilizatori
    for (auto u : utilizatori) {
        if (u->id == id) continue;
        for (auto it = u->conversatii.begin(); it != u->conversatii.end(); ) {
            if (it->idDestinatar == id) it = u->conversatii.erase(it);
            else ++it;
        }
    }
    // ștergem utilizatorul
    for (auto it = utilizatori.begin(); it != utilizatori.end(); ++it) {
        if ((*it)->id == id) {
            delete *it;
            utilizatori.erase(it);
            break;
        }
    }
    currentUser = nullptr;
    cout << "Cont sters cu succes!\n";
    saveData();
}

Utilizator* gasesteUtilizator(int id) {
    for (auto u : utilizatori) {
        if (u->id == id) return u;
    }
    return nullptr;
}

void inregistreazaUtilizator() {
    int id; string nume;
    cout << "ID unic: "; cin >> id; cin.ignore();
    cout << "Nume: "; getline(cin, nume);

    if (gasesteUtilizator(id)) {
        cout << "ID-ul exista deja!\n";
        return;
    }
    Utilizator* u = new Utilizator(id, nume);
    utilizatori.push_back(u);
    saveData();
    cout << "Utilizator inregistrat!\n";
}

void autentificaUtilizator() {
    int id;
    cout << "ID: "; cin >> id; cin.ignore();
    Utilizator* u = gasesteUtilizator(id);
    if (!u) throw invalid_argument("ID invalid!");
    currentUser = u;
    cout << "Bine ai venit, " << u->nume << "!\n";
}

// ===================== SALVARE DATE (acum foarte clar) =====================
void saveData() {
    ofstream file(filename);
    if (!file.is_open()) {
        cout << "Eroare la salvare!\n";
        return;
    }

    file << "=== SISTEM CHAT - DATE SALVATE ===\n";
    file << "Numar total utilizatori: " << utilizatori.size() << "\n\n";

    for (auto user : utilizatori) {
        file << "--- UTILIZATOR ---\n";
        file << "ID: " << user->id << "\n";
        file << "Nume: " << user->nume << "\n";
        file << "Numar conversatii: " << user->conversatii.size() << "\n\n";

        for (size_t i = 0; i < user->conversatii.size(); ++i) {
            auto& conv = user->conversatii[i];
            file << "  Conversatie " << (i+1) << " - cu utilizatorul ID " << conv.idDestinatar << "\n";
            file << "  Numar mesaje: " << conv.mesaje.size() << "\n";

            for (size_t j = 0; j < conv.mesaje.size(); ++j) {
                auto& m = conv.mesaje[j];
                file << "    Mesaj " << (j+1) << ":\n";
                file << "      Expeditor: " << m.expeditorNume << "\n";
                file << "      Continut: " << m.continut << "\n";
                file << "      Data si ora: " << m.timestamp << "\n";
            }
            file << "\n";
        }
        file << "\n";
    }

    file << "=== SFARSIT FISIER ===\n";
    file.close();
    cout << "Datele au fost salvate in utilizatori.txt (format clar)\n";
}
// ===================== INCARCARE DATE (VERSIUNE REPARATĂ - TOȚI UTILIZATORII) =====================
void loadData() {
    ifstream file(filename);
    if (!file.is_open()) {
        cout << "Fișierul utilizatori.txt nu exista inca. Se va crea la prima salvare.\n";
        return;
    }

    string line;

    // Sarim peste header până găsim primul utilizator
    while (getline(file, line)) {
        if (line.find("--- UTILIZATOR ---") != string::npos) {
            break;
        }
    }

    while (true) {
        // Dacă nu suntem pe un marker de utilizator, citim mai departe
        if (line.find("--- UTILIZATOR ---") == string::npos) {
            if (!getline(file, line)) break;
            continue;
        }

        // === Citim un utilizator ===
        getline(file, line);                    // linia cu ID:
        int id = stoi(line.substr(line.find(":") + 1));

        getline(file, line);                    // linia cu Nume:
        string nume = line.substr(line.find(":") + 2);

        Utilizator* u = new Utilizator(id, nume);

        getline(file, line);                    // linia cu Numar conversatii:

        // === Citim conversațiile utilizatorului ===
        while (getline(file, line)) {
            if (line.find("Conversatie ") != string::npos) {
                // Conversație nouă
                size_t pos = line.find("ID ") + 3;
                int idDest = stoi(line.substr(pos));

                Conversatie conv;
                conv.idDestinatar = idDest;

                getline(file, line);            // Numar mesaje:

                // === Citim mesajele din conversație ===
                while (getline(file, line)) {
                    if (line.find("Mesaj ") != string::npos) {
                        Mesaj m;

                        getline(file, line); // Expeditor:
                        m.expeditorNume = line.substr(line.find(":") + 2);

                        getline(file, line); // Continut:
                        m.continut = line.substr(line.find(":") + 2);

                        getline(file, line); // Data si ora:
                        m.timestamp = line.substr(line.find(":") + 2);

                        conv.mesaje.push_back(m);
                    }
                    else if (line.find("Conversatie ") != string::npos || 
                             line.find("--- UTILIZATOR ---") != string::npos || 
                             line.find("=== SFARSIT") != string::npos) {
                        // Punem linia înapoi ca să o citească bucla exterioară
                        file.seekg(-static_cast<long>(line.length()) - 1, ios::cur);
                        break;
                    }
                }
                u->conversatii.push_back(conv);
            }
            else if (line.find("--- UTILIZATOR ---") != string::npos || 
                     line.find("=== SFARSIT") != string::npos) {
                // Am ajuns la următorul utilizator → punem linia înapoi
                file.seekg(-static_cast<long>(line.length()) - 1, ios::cur);
                break;
            }
        }

        utilizatori.push_back(u);
        cout << "Utilizator incarcat: ID " << id << " - " << nume << endl;

        if (!getline(file, line)) break;   // trecem la următorul utilizator
    }

    file.close();
    cout << "\n=== Incarcare finalizata: " << utilizatori.size() 
         << " utilizatori in memorie ===\n";
}