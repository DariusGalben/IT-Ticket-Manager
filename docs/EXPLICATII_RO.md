# Explicații simple despre cod

## Cum circulă datele

`main.cpp` citește ce alegi din meniu. Apelează metode din `TicketManager`, care lucrează cu obiectele `Ticket`. După o modificare, meniul cere salvarea managerului în fișier.

## Ticket: un singur tichet

`Ticket.h` declară clasa; `Ticket.cpp` implementează metodele. Atributele private sunt ID, titlu, descriere, stare și prioritate. Constructorul verifică datele și pune starea inițială `Open`. Getter-ele sunt `const`, deci le poți apela și pentru un obiect citit printr-o referință constantă. `setStatus()` modifică obiectul, deci nu este `const`.

`enum class` definește valori denumite. Am stabilit explicit valorile 1, 2, 3, atât pentru stări, cât și pentru priorități. `static_cast<Priority>(choice)` convertește numărul ales în tipul Priority. Conversia nu validează singură numărul: verificăm intervalul înainte, iar constructorul validează și el prioritatea.

Funcția internă `checkedText()` elimină spațiile de la margini și respinge textul gol, pe mai multe linii sau prea lung. Funcția se află într-un namespace anonim, deci este un detaliu al acestui fișier.

## TicketManager: colecția

`std::vector<Ticket>` păstrează obiectele și își gestionează memoria. `nextId` este următorul ID disponibil. Creăm tichetul, îl adăugăm cu `push_back()`, apoi creștem ID-ul. Dacă validarea eșuează, nu consumăm un ID.

`const std::vector<Ticket>& getTickets() const` oferă acces la colecție fără o copie și fără să permită modificarea ei prin referința returnată. Primul `const` protejează colecția returnată; ultimul arată că metoda nu modifică managerul.

`for (Ticket& ticket : tickets)` parcurge obiectele originale și permite modificări. `for (const Ticket& ticket : tickets)` le parcurge fără copii, doar pentru citire.

## Căutarea și pointerii

`findTicket(id)` returnează adresa obiectului găsit sau `nullptr` dacă nu există. `const Ticket*` este un pointer prin care putem doar citi tichetul. În meniu verificăm că nu este `nullptr`, apoi `*ticket` ne dă obiectul pentru afișare.

Nu folosim `new` sau `delete`: vectorul deține obiectele. Pointerul returnat nu trebuie șters și nu trebuie păstrat după adăugări sau încărcări care pot muta elementele vectorului.

## Filtrarea

Construim un vector rezultat. Parcurgem tichetele și adăugăm în rezultat copiile celor cu starea/prioritatea cerută. Dacă nu există potriviri, rezultatul este gol. Metoda este ușor de înțeles, dar implică o parcurgere liniară și copii ale rezultatelor.

## Citirea din meniu

Folosim `getline()` pentru fiecare linie, inclusiv pentru numere. Pentru numere, `istringstream` încearcă să extragă un `int`. Verificăm să nu rămână alte caractere și să fie în interval. Așa respingem `abc`, `2abc`, `1.5` sau numere prea mari.

Funcțiile de citire returnează `false` dacă intrarea se închide (EOF); meniul se oprește. Introducerea unei valori greșite afișează un mesaj și repetă întrebarea.

## Salvarea

`ofstream` scrie în fișier. Prima linie păstrează versiunea formatului și nextId. Fiecare linie următoare păstrează un tichet. `std::quoted()` scrie text între ghilimele și tratează ghilimelele și backslash-urile din text.

Scriem mai întâi în `.tmp` și verificăm închiderea fișierului. Fișierul vechi devine `.bak`, iar fișierul temporar devine principal. Dacă instalarea noii versiuni eșuează, încercăm restaurarea celei vechi. Backup-ul rămâne copia salvării precedente. Pentru o oprire bruscă a calculatorului nu există garanții de bază de date; README-ul explică recuperarea.

`dirty` înseamnă că avem modificări în memorie care încă nu au fost salvate. După o salvare reușită devine `false`. Dacă salvarea eșuează, datele rămân în memorie și utilizatorul poate reîncerca.

## Încărcarea

`ifstream` citește fișierul. Verificăm antetul, fiecare câmp, intervalele și ID-urile duplicate. `std::set<int>` reține ID-urile deja întâlnite. Construim o colecție temporară și înlocuim colecția managerului doar după verificarea întregului fișier.

`std::move(loaded)` transferă conținutul colecției temporare către manager. Nu este necesar să înveți acum toate detaliile semanticii de mutare; aici evită copierea întregului vector.

## Erorile

`throw std::invalid_argument(...)` semnalează date invalide. `throw std::runtime_error(...)` semnalează o operație nereușită, de exemplu un fișier invalid. Codul din `try` poate semnala asemenea erori; `catch (const std::exception& error)` le prinde și afișează `error.what()`.

La pornire, un fișier invalid oprește programul. În timpul meniului, o operație greșită afișează o eroare și revine la meniu, pe cât posibil.

## Testele și CMake

Testele creează date temporare și verifică rezultatele prin `require()`. Dacă o condiție nu este îndeplinită, testul raportează eșecul. Aceste verificări rămân active și în Release, spre deosebire de unele utilizări ale lui `assert`.

CMake descrie ce fișiere se compilează și cum sunt legate. `ticket_core` conține clasele; atât aplicația, cât și testele folosesc acest cod. `ctest` execută testele înregistrate. Python este folosit doar opțional, pentru a introduce automat date în meniul programului și a verifica răspunsurile.

## Ce să poți explica la un interviu

- De ce Ticket și TicketManager au responsabilități diferite.
- De ce folosim `private`, referințe și metode `const`.
- Cum evităm refolosirea ID-urilor după repornire.
- De ce validăm fișierul înainte să înlocuim datele din memorie.
- Cum reacționează aplicația la o salvare eșuată.
- Limitele proiectului: un singur utilizator, fără acces concurent, fără tranzacții de bază de date.
