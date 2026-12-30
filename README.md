# Digital Exeat System

**CSC 201: Computer Programming (C), Group 7, Fountain University, Osogbo**

Digital passes in place of paper exeat booklets. Students ask on their phones, a hall warden or Student Affairs answers, the guardian is told, and security scans one code at the gate.

**Try it: <https://digital-exeat.businesskemkud2000.workers.dev>**

![The student, the warden, Student Affairs and the gate side by side](screenshots/01-four-pages.png)

The project shows the Week 8 topic, Functions and Modular Program Design. Every rule is a C function that is written once, and two programs use it: the website and a program for the terminal. The [16 group members](#group-members) each explain one part.

This is a class project. It is not an official website of the university, and every person in it is made up.

## What it does

- Opens a different page for students, hall wardens, Student Affairs and security.
- Blocks a student who is on academic or disciplinary hold before a request can be sent.
- Creates a PIN and a QR code when a request is approved. One code covers one trip: out once, back once.
- Tells the guardian about the approval, the exit, the return and a missed return time.
- Records the exact time of every exit and return, and which officer recorded it.
- Flags a late student by itself, even when nobody is using the site. Coming back late puts the student on hold.
- Lets a student who is out ask for more time.
- Blocks home exeats on closed dates, such as exam weeks.
- Updates every open page at once. The pass appears on the student's phone the moment it is approved.
- Shows the pass without a network, because the gate may be far from the Wi-Fi.
- Gives Student Affairs a report that opens in Excel.

## The practice copy

Every visitor gets a private set of made-up students, so nobody can spoil another person's try. A practice copy never contacts a guardian. It is deleted after a week without use.

Its clock can be moved forward. That is how a trip of three days, or a late return, can be shown in one minute.

## Live demonstration

1. Open the site and choose **Try it with made-up students**. On a laptop, all four pages are next to each other.
2. As Aisha, fill in a **day exeat** and send it. The request appears on the warden's page without reloading.
3. Approve it as the warden. The pass appears on Aisha's page.
4. Type her PIN at the gate and let her out. To use phones as well, choose **Add a phone** and scan the pass with the gate's camera.
5. Choose **1 day later**. Aisha is flagged as overdue on the page of Student Affairs.
6. Let her in with the same PIN. The return is late, so she goes on hold.
7. Type the PIN a third time. It is refused.
8. Play Tunde Ojo and try to ask for a day exeat. He is on hold, so the form does not let him.

If the internet fails, show the same steps in the terminal version.

## Run the terminal version

You need a C compiler such as gcc. Open a terminal in this folder and type:

```
gcc -std=c99 core/*.c terminal/*.c lib/*.c -o exeat
```

Then start the program:

| Where | Type |
| --- | --- |
| Windows Command Prompt | `exeat` |
| Windows PowerShell | `.\exeat` |
| Linux or Mac | `./exeat` |

If Windows says that gcc is not recognised, use Code::Blocks or Dev-C++. Create an empty console project **in this folder**, add every file from `core`, `terminal` and `lib`, then build and run it.

The first time, the program fills itself with made-up people. All of them have the password `practice123`:

| Who | ID |
| --- | --- |
| Student, clear | `CSC/24/0101` |
| Student on disciplinary hold | `CSC/24/0102` |
| Student who is overdue | `ECO/24/0078` |
| Hall warden, Hall 1 | `W01` |
| Hall warden, Hall 2 | `W02` |
| Student Affairs | `SA01` |
| Security | `SEC01` |

To start again, delete the text files in the `data` folder.

![The student's pass in the terminal](screenshots/12-terminal-pass.png)

The [screenshots](screenshots) folder has 13 pictures of the software and 6 of the source code.

## How the program is organised

| Folder | What is in it |
| --- | --- |
| `core` | The rules and the records. Both programs use these files. |
| `terminal` | The menus of the terminal version |
| `web/c` | The part in C that answers the web pages |
| `web/public` | The web pages: HTML, CSS and JavaScript |
| `web/worker.js` | The host. It receives requests, keeps the files and sends messages. |
| `lib` | Two free libraries: QR codes and SHA-256 |
| `tests` | Two programs that check the others |

The files in `core`:

| File | Job |
| --- | --- |
| `models.h` | The structures and limits that all files share |
| `rules.c` | Every rule about who may leave and when |
| `requests.c` | What a student can do: apply, cancel, ask for more time |
| `approval.c` | Where staff approve or refuse |
| `gate.c` | The PIN, and every exit and return |
| `status.c` | The checks that the program runs by itself |
| `records.c` | Finds, adds and changes people and closed dates |
| `reports.c` | Totals, and the file for Excel |
| `notify.c` | Messages to guardians |
| `auth.c` | Protects and checks passwords |
| `storage.c` | Turns records into text files and back |
| `dates.c`, `text.c`, `answers.c` | Dates, safe copying of text, and the sentences for every answer |
| `sample.c` | The made-up people |
| `platform.h` | Three functions that differ between a computer and a website |

`platform.h` is what makes one core fit two programs. It declares `readFile()`, `writeFile()` and `randomBytes()`. They are defined once in `terminal/platform.c` and once in `web/c/platform.c`, and the other files never know which version is running.

A browser cannot run C by itself, so `web/build.sh` compiles the C code to WebAssembly (`web/exeat.wasm`), which the host can run.

## Where the Week 8 topics appear

| Topic | Example |
| --- | --- |
| Library functions | `printf()`, `strcmp()`, `toupper()`, `time()`, `qsort()` |
| Declaration, definition and call | `letOut()` is declared in `gate.h`, defined in `gate.c`, and called by the terminal menu and by the website |
| Parameters and arguments | `sendNotice(r, s, message, now)` receives a different student and message each time |
| Return types | `int checkEligibility()`, `float onTimeRate()`, `double hoursLate()`, `char askYesNo()`, `void printTitle()` |
| Modularity | Each `.c` file has one job and a `.h` file that declares its functions |
| Code reuse | `sendNotice()` is written once and called from six places. The whole `core` folder is used by two programs. |

## Tests

```
gcc -std=c99 core/*.c lib/*.c terminal/platform.c tests/test_core.c -o test_core
gcc -std=c99 core/*.c lib/*.c web/c/*.c tests/test_web.c -o test_web
```

Run both from this folder. They should end with `179 checks passed, 0 failed.` and `72 checks passed, 0 failed.` The second one also sends 20,000 random requests to prove that strange input cannot crash the site. GitHub runs both after every change, on Windows and Linux.

## Host it

The site runs on the free plan of Cloudflare Workers. With Node.js installed, open a terminal in this folder. On Windows use Command Prompt, because PowerShell often blocks `npx`. Then type:

```
npx wrangler login
npx wrangler deploy
```

**Real accounts.** Practice copies need no set-up. To use the site with real accounts:

1. Type `npx wrangler secret put SETUP_KEY` and enter a key of your own.
2. Open `/app` on the site, choose **I host this website**, and enter the key.
3. This makes the first Student Affairs account, which then adds the staff and the students.

**Real messages.** Without these keys, messages are only kept on the Messages page. Add each one with `npx wrangler secret put NAME`:

| To send | Service | Keys |
| --- | --- | --- |
| Email | [Resend](https://resend.com) | `RESEND_API_KEY`, `MAIL_FROM` |
| SMS | [Termii](https://termii.com) | `TERMII_API_KEY`, `TERMII_URL`, `TERMII_SENDER` |

Never put a key in a file of this repository.

## Limits

- It holds 500 students and 2,500 exeats. The numbers are in `core/models.h`.
- Email and SMS were tested with a stand-in for each service, not with a real account.
- The 48 hours of notice and the one home exeat a month are our starting values, not the university's rules. Change them in `core/models.h`.
- A real launch needs the agreement of Student Affairs, because the site would hold personal details of students and guardians.

## Group members

| No. | Name | Topic | Code to explain |
| --- | --- | --- | --- |
| 1 | | The exeat problem, the four users and the website | `terminal/main.c`: `main()`, `logIn()` |
| 2 | | What a function is, and why we use them | `core/dates.c`: `timeNow()`, `sameDay()`, `formatHours()` |
| 3 | | Library functions | `core/text.c`: `copyText()`, `toUpperText()` |
| 4 | | User-defined functions, with the calculator practical | `core/requests.c`: `applyForExeat()`, `cancelExeat()` |
| 5 | | Defining a function | `core/gate.c`: `makePin()`, `findByPin()` |
| 6 | | Declaring, defining and calling a function | `core/gate.h` and `core/gate.c`: `letOut()`, `letIn()` |
| 7 | | Parameters | `core/rules.c`: `checkStanding()`, `checkEligibility()` |
| 8 | | Arguments, and how they differ from parameters | `core/approval.c`: `canDecide()`, `approveExeat()`, `refuseExeat()` |
| 9 | | Return types int and char | `terminal/input.c`: `readInt()`, `askYesNo()` |
| 10 | | Return types float and double | `core/reports.c`: `onTimeRate()`; `core/rules.c`: `hoursLate()` |
| 11 | | Return type void | `terminal/screen.c`: `printTitle()`, `printStatus()`, `printQr()` |
| 12 | | What modularity is | `core/models.h`, `core/platform.h`: how one core fits two programs |
| 13 | | Why modularity matters | `core/records.c`: `addStudent()`, `editStudent()`, `setHold()` |
| 14 | | Code reuse | `core/notify.c`: `sendNotice()`; `core/auth.c`: `checkLogin()` |
| 15 | | How modularity and code reuse work together | `core/storage.c`: `saveExeats()`, `loadExeats()`; `web/c/actions.c`: the table of actions |
| 16 | | Testing, hosting, limits and conclusion | `tests/test_core.c`; `core/status.c`: `updateStatuses()` |

## Credit

- [QR Code generator](https://github.com/nayuki/QR-Code-generator) by Project Nayuki (MIT License), in `lib`
- [SHA-256](https://github.com/B-Con/crypto-algorithms) by Brad Conte (public domain), in `lib`
- [jsQR](https://github.com/cozmo/jsQR) by Cosmo Wolfe (Apache License 2.0), which reads the QR code in the camera picture
- [Archivo](https://github.com/Omnibus-Type/Archivo) by Omnibus-Type (SIL Open Font License), the typeface
