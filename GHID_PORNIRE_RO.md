# Ghid de pornire — IT Ticket Manager

## 1. Înlocuiește versiunea veche

1. Închide programul dacă rulează.
2. Fă o copie a folderului tău actual, ca rezervă. Verifică să incluzi și folderul ascuns `.git` în acea copie.
3. Extrage arhiva primită. În ea este un folder `it-ticket-manager`.
4. Copiază **conținutul** acestui folder în folderul proiectului tău existent. Acceptă înlocuirea fișierelor cu același nume.
5. Păstrează folderul `.git` existent. Nu șterge întregul proiect și nu executa din nou `git init`.
6. Arhiva nu conține un folder `data` cu tichete personale, deci nu îți înlocuiește datele existente. Date din alte formate nu sunt importate automat.

Fișierele `.h` intră în `include`, iar cele `.cpp` ale aplicației în `src`. Înlocuiește toate cele cinci fișiere ale aplicației împreună; nu combina noul `main.cpp` cu clasele vechi.

Fișierele din arhivă sunt salvate în UTF-8. Aplicația și README-ul sunt în engleză; acest ghid și explicațiile sunt în română.

## 2. Deschide proiectul și compilează

În terminalul WSL, dacă ai păstrat locația de la început:

```bash
cd /mnt/e/it-ticket-manager
code .
mkdir -p build
g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude src/main.cpp src/Ticket.cpp src/TicketManager.cpp -o build/ticket-manager
./build/ticket-manager
```

Dacă ai mutat proiectul, intră în directorul lui actual. Comenzile `g++` funcționează și pe Linux nativ; calea `/mnt/e/...` este specifică WSL.

Dacă lipsește `g++`, pe Ubuntu/WSL instalează-l cu `sudo apt update`, apoi `sudo apt install build-essential`.

Pentru compilarea prin CMake:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
./build/ticket-manager
```

Dacă CMake lipsește, pe Ubuntu/WSL folosește `sudo apt install cmake`. Dacă folderul `build` conține configurări CMake dintr-o altă locație, folosește un director nou: înlocuiește `build` cu `build-final` în toate cele patru comenzi.

## 3. Verifică manual

1. Alege 1 și creează un tichet cu prioritatea 3 (High).
2. Creează încă unul, cu prioritatea 1 (Low).
3. Alege 2 pentru listă.
4. Alege 3 și ID-ul primului tichet pentru detalii.
5. Alege 4, ID-ul primului și starea 2 (In progress).
6. Alege 5 și starea 2: trebuie să apară doar primul.
7. Alege 6 și prioritatea 1: trebuie să apară doar al doilea.
8. Încearcă un ID inexistent și text precum `abc` la meniu.
9. Ieși cu 0 și pornește aplicația din nou din același director.
10. Verifică tichetele și starea salvată. Creează încă unul și verifică ID-ul următor.

La prima utilizare, programul creează `data/tickets.txt` când salvezi. Modificările sunt salvate automat. Mesajul `Saved to:` confirmă salvarea. Opțiunea 7 permite salvarea manuală.

## 4. Salvează versiunea în Git

După compilare și teste, din directorul proiectului:

```bash
git status
git add .gitignore CMakeLists.txt README.md GHID_PORNIRE_RO.md include src tests docs examples .github
git diff --cached --stat
git commit -m "Complete ticket manager with persistence, filters and tests"
```

Aceste comenzi nu publică nimic. `.gitignore` exclude fișierele compilate, datele de lucru și copiile de rezervă. Dacă ai urmărit deja date personale cu Git înainte de această versiune, `.gitignore` nu le elimină automat din istoric; verifică `git status` și fișierele urmărite înainte de publicare.

## 5. Publicarea ulterioară pe GitHub

Proiectul este pregătit pentru publicare, dar nu a fost încărcat automat.

1. Creează pe contul tău un repository public numit `it-ticket-manager`.
2. Creează-l gol, fără README sau `.gitignore` generate de GitHub, deoarece acestea există deja local.
3. Verifică `git remote -v`. Dacă nu ai un remote `origin`, îl poți adăuga cu URL-ul repository-ului creat.
4. Din proiectul local, după ce ai înlocuit NUMELE_TAU_GITHUB:

```bash
git branch -M main
git remote add origin https://github.com/NUMELE_TAU_GITHUB/it-ticket-manager.git
git push -u origin main
```

Dacă `origin` există deja, nu repeta `git remote add`; verifică întâi dacă indică repository-ul dorit. Urmează metoda de autentificare oferită de GitHub; parola contului nu se folosește drept parolă Git pentru HTTPS.

Workflow-ul inclus va încerca să compileze și să testeze proiectul în GitHub Actions după publicare. Nu a fost rulat pe GitHub în această sesiune.

Descriere scurtă pentru repository:

> C++17 console application for managing IT support tickets, with automatic IDs, status and priority filters, persistent storage, input validation and automated tests.

Descriere pentru secțiunea Projects de pe LinkedIn (de folosit după ce poți explica și demonstra codul):

> IT Ticket Manager — Personal C++ Project. A console application for creating and managing IT support tickets. Features include automatic IDs, status updates, search and filtering, persistent text-file storage, input validation, automated tests and a CMake build. Built as a learning project to practice object-oriented programming and reliable file handling.

Prezintă-l ca proiect personal, nu ca experiență de angajare. Citește explicațiile și rulează testele înainte de a-l discuta la un interviu.
