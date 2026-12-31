# Digital Exeat System

**CSC 201: Computer Programming (C), Group 7, Fountain University, Osogbo**

Digital passes in place of paper exeat booklets. A student asks on a phone, and the guardian is told at once. The hostel approves first, then Student Affairs, and the main gate gives the final approval by scanning one code. While the student is away, the guardian and Student Affairs can follow the trip on a map.

**Try it: <https://digital-exeat.businesskemkud2000.workers.dev>**

![The pages of the student, the hostel, Student Affairs, the main gate and the guardian side by side](screenshots/01-five-pages.png)

The project shows the Week 8 topic, Functions and Modular Program Design. Every rule is a C function that is written once, and two programs use it: the website and a program for the terminal. The project is split into [17 parts](#the-17-parts), one for each member of the group.

This is a class project. It is not an official website of the university, and every person in it is made up.

## Who approves an exeat

1. The student sends a request. The guardian gets a message about it at that moment.
2. The hostel management approves first. That is the hall warden.
3. Student Affairs approves next. Now the pass appears on the student's phone, with a PIN and a QR code.
4. Security at the main gate gives the final approval. The officer scans the code, compares the ID card and approves the exit.

<p>
  <img src="screenshots/03-student-asks.png" width="19%" align="top" alt="The student asks for a day exeat to Ilorin">
  <img src="screenshots/04-guardian-told-at-once.png" width="19%" align="top" alt="The guardian has a message about the request, which is not approved yet">
  <img src="screenshots/05-hostel-approves.png" width="19%" align="top" alt="The hostel has approved the request, and Student Affairs is next">
  <img src="screenshots/06-student-affairs-approves.png" width="19%" align="top" alt="Student Affairs has approved it as well">
  <img src="screenshots/09-gate-final-approval.png" width="19%" align="top" alt="The main gate sees both approvals and gives the final one">
</p>

Every kind of exeat takes these steps, an emergency too. The student sees on the slip who has signed and who is next. If the hostel or Student Affairs refuses, the request ends there, the student reads the reason, and the guardian is told. If a hall has no warden, Student Affairs decides alone.

## What it does

- Opens a different page for students, hostel management, Student Affairs, security and guardians.
- Blocks a student who is on academic or disciplinary hold before a request can be sent.
- Takes every request to the hostel, to Student Affairs and to the main gate, in that order.
- Creates a PIN and a QR code when Student Affairs has approved. One code covers one trip: out once, back once.
- Tells the guardian about the request at once, and then about the answer, the exit, the return and a missed return time.
- Records the exact time of every exit and return, and which officer recorded it.
- Flags a late student by itself, even when nobody is using the site. Coming back late puts the student on hold.
- Draws the road map of every trip, with the time at each stop on the way there and on the way back.
- Shows Student Affairs all the students who are away on one live map, and shows each guardian their own student.
- Warns when a student can no longer be back in time, before the student is late.
- Lets a student who is out ask Student Affairs for more time.
- Blocks home exeats on closed dates, such as exam weeks.
- Updates every open page at once. The pass appears on the student's phone the moment it is approved.
- Shows the pass without a network, because the gate may be far from the Wi-Fi.
- Gives Student Affairs a report that opens in Excel.

## Following a trip

![Student Affairs sees every student who is away on one map](screenshots/11-map-of-everybody.png)

1. The request names the nearest town. The program knows the road from the school to 87 towns, with the stops on the way. It refuses a trip that is too short for the road.
2. On the pass, the student presses **Share my location**.
3. At the gate, the guardian gets a message with a private link to the trip.
4. The phone sends its place about once a minute. A C function finds the nearest point of the road, so the program knows how many km the student has done, which stops are behind, and when to expect the student.
5. The map and the road map move on every open page. The guardian gets a message when the student arrives.
6. **Open in Google Maps** shows the student's last place in the Google Maps app, which can also give the way to it.

A phone that cannot find its place is no problem. The student chooses a stop on the road and says "I am here".

The location is private:

- It is recorded only between the gate and the return, and only while the student shares it. The student can stop at any time.
- Only the student, the guardian with the link, and Student Affairs can see it. The hostel and security cannot.
- The guardian's link closes a day after the return. Every place is deleted a week after the return.
- The service that sends the map, Google or OpenStreetMap, can see which area is on the screen. It gets no names.

**What a website cannot do.** A browser reads the location only while the page is open and the screen is on. The page keeps the screen on by itself. When the student locks the phone or opens another app, the map keeps the last place and its time, and goes on when the page is open again. Only an installed app could follow a locked phone.

## The practice copy

Every visitor gets a private set of made-up students, so nobody can spoil another person's try. A practice copy never contacts a guardian. It is deleted after a week without use.

Its clock can be moved forward. That is how a trip of three days, or a late return, can be shown in one minute.

## Live demonstration

1. Open the site and choose **Try it with made-up students**. On a laptop, all five pages are next to each other.
2. Look at Kunle on the page of Student Affairs. He cannot be back in time, so the program says so before he is late.
3. As Aisha, ask for a **day exeat** to Ilorin. The guardian's page gets a message at once, and the request appears on the hostel's page without reloading.
4. Approve it as the hostel. It moves on to Student Affairs. Approve it there too, and the pass appears on Aisha's page. Press **Share my location** there.
5. Type her PIN at the main gate and choose **Approve exit**. To use phones as well, choose **Add a phone** and scan the pass with the gate's camera.
6. Open the link in the newest message on the guardian's page.
7. Choose **Play the trip**. The clock runs fast, and Aisha travels on the map of Student Affairs and on the guardian's page until she arrives. Choose it again to bring her back to the gate.
8. Let her in with the same PIN. Then type the PIN a third time. It is refused.
9. By now Kunle is overdue. At the gate, choose **Lost PIN?**, type his matric number `MTH/24/0019` and let him in. The return is late, so he goes on hold.
10. Play Tunde Ojo and try to ask for a day exeat. He is on hold, so the form does not let him.

After 17:00 there is no time left for Ilorin on the same day. Choose a nearer town, such as Ikirun.

If the internet fails, show the same steps in the terminal version.

## Run the terminal version

You need a C compiler such as gcc. Open a terminal in this folder and type:

```
gcc -std=c99 core/*.c terminal/*.c lib/*.c -lm -o exeat
```

`-lm` adds the mathematics library, for `sqrt()` and `cos()`.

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
| Hostel management, Hall 1 | `W01` |
| Hostel management, Hall 2 | `W02` |
| Student Affairs | `SA01` |
| Security | `SEC01` |

To start again, delete the text files in the `data` folder.

![The student's pass in the terminal](screenshots/18-terminal-pass.png)

The terminal has no map, so it writes the road map in letters. The [screenshots](screenshots) folder has 20 pictures of the software and 8 of the source code.

## How the program is organised

| Folder | What is in it |
| --- | --- |
| `core` | The rules and the records. Both programs use these files. |
| `terminal` | The menus of the terminal version |
| `web/c` | The part in C that answers the web pages |
| `web/public` | The web pages: HTML, CSS and JavaScript |
| `web/worker.js` | The host. It receives requests, keeps the files and sends messages. |
| `web/public/lib` | Two free libraries for the web pages: the map and the QR scanner |
| `lib` | Two free libraries in C: QR codes and SHA-256 |
| `tests` | Two programs that check the others |

The files in `core`:

| File | Job |
| --- | --- |
| `models.h` | The structures and limits that all files share |
| `rules.c` | Every rule about who may leave and when |
| `requests.c` | What a student can do: apply, cancel, ask for more time |
| `approval.c` | Whose turn it is, and the approvals of the hostel and Student Affairs |
| `gate.c` | The PIN, the final approval at the gate, and every exit and return |
| `status.c` | The checks that the program runs by itself |
| `records.c` | Finds, adds and changes people and closed dates |
| `reports.c` | Totals, and the file for Excel |
| `notify.c` | Messages to guardians |
| `towns.c` | The table of 87 towns, and the road to each of them |
| `roads.c` | Builds a road from the table and measures distances |
| `trail.c` | The places where a student has been on one trip |
| `journey.c` | How far a student is, and the time at every stop of the road map |
| `tracking.c` | The rules about a student's location |
| `auth.c` | Protects and checks passwords |
| `storage.c` | Turns records into text files and back |
| `dates.c`, `text.c`, `answers.c` | Dates, safe copying of text, and the sentences for every answer |
| `sample.c`, `pretend.c` | The made-up people, and their made-up phones |
| `platform.h` | Four functions that differ between a computer and a website |

`platform.h` is what makes one core fit two programs. It declares `readFile()`, `writeFile()`, `deleteFile()` and `randomBytes()`. They are defined once in `terminal/platform.c` and once in `web/c/platform.c`, and the other files never know which version is running.

The map on the web pages works the same way. `web/public/js/map.js` decides which roads and students are on it. `google.js` draws them on Google's map and `openmap.js` on a map of OpenStreetMap, with functions of the same names.

A browser cannot run C by itself, so `web/build.sh` compiles the C code to WebAssembly (`web/exeat.wasm`), which the host can run.

## Where the Week 8 topics appear

| Topic | Example |
| --- | --- |
| Library functions | `printf()`, `strcmp()`, `toupper()`, `time()`, `qsort()`, `sqrt()`, `cos()` |
| Declaration, definition and call | `letOut()` is declared in `gate.h`, defined in `gate.c`, and called by the terminal menu and by the website |
| Parameters and arguments | `sendNotice(r, s, message, now)` receives a different student and message each time |
| Return types | `int checkEligibility()`, `float onTimeRate()`, `double kmBetween()`, `char askYesNo()`, `void printTitle()` |
| Modularity | Each `.c` file has one job and a `.h` file that declares its functions |
| Code reuse | `sendNotice()` is written once and called from nine places. The whole `core` folder is used by two programs. |

## Tests

```
gcc -std=c99 core/*.c lib/*.c terminal/platform.c tests/test_core.c -lm -o test_core
gcc -std=c99 core/*.c lib/*.c web/c/*.c tests/test_web.c -lm -o test_web
```

Run both from this folder. They should end with `288 checks passed, 0 failed.` and `122 checks passed, 0 failed.` The second one also sends 20,000 random requests to prove that strange input cannot crash the site. GitHub runs both after every change, on Windows and Linux.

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

**Google's map.** Without a key, the site shows a map of OpenStreetMap. To show Google's map:

1. Open [Google's page for a Maps Demo Key](https://mapsplatform.google.com/maps-demo-key/) and sign in with a personal Google account. The key is free and needs no bank card.
2. Type `npx wrangler secret put GOOGLE_MAPS_KEY` and paste the key.
3. Reload the site.

The demo key is only for testing. It gives about 100 maps a day, and one visit to the practice copy uses two. When they are used up, or when Google does not answer, the site changes to the map of OpenStreetMap by itself.

For real use, Google asks for a [key with a billing account](https://developers.google.com/maps/documentation/javascript/get-api-key). Every visitor's browser can read this key, so limit it in the Google console to the address of your site, without a path.

Never put a key in a file of this repository.

## Limits

- It holds 500 students and 2,500 exeats. The numbers are in `core/models.h`.
- Location sharing works only while the student's page is open, as explained [above](#following-a-trip).
- Google's map needs a key from the person who [hosts the site](#host-it), and the free key has a daily limit.
- Expected times assume that a bus makes 50 km in an hour. The number is `BUS_SPEED` in `core/models.h`. The roads are simplified, so a distance can be a few percent off.
- Email and SMS were tested with a stand-in for each service, not with a real account.
- The 48 hours of notice, the one home exeat a month and the 10 requests a day are our starting values, not the university's rules. Change them in `core/models.h`.
- A real launch needs the agreement of Student Affairs, the students and their guardians, because the site would hold personal details and locations.

## The 17 parts

Each member of the group explains one part.

| Part | Topic | Code to explain |
| --- | --- | --- |
| 1 | The exeat problem, the five users and the website | `terminal/main.c`: `main()`, `logIn()` |
| 2 | What a function is, and why we use them | `core/dates.c`: `timeNow()`, `sameDay()`, `formatHours()` |
| 3 | Library functions | `core/text.c`: `copyText()`, `toUpperText()` |
| 4 | User-defined functions, with the calculator practical | `core/requests.c`: `applyForExeat()`, `cancelExeat()` |
| 5 | Defining a function | `core/gate.c`: `makePin()`, `findByPin()` |
| 6 | Declaring, defining and calling a function | `core/gate.h` and `core/gate.c`: `letOut()`, `letIn()` |
| 7 | Parameters | `core/rules.c`: `checkStanding()`, `checkEligibility()` |
| 8 | Arguments, and how they differ from parameters | `core/approval.c`: `whoseTurn()`, `canDecide()`, `approveExeat()`; `core/tracking.c`: `measure()` |
| 9 | Return types int and char | `terminal/input.c`: `readInt()`, `askYesNo()` |
| 10 | Return types float and double | `core/reports.c`: `onTimeRate()`; `core/roads.c`: `kmBetween()` |
| 11 | Return type void | `terminal/screen.c`: `printTitle()`, `printStatus()`, `printQr()` |
| 12 | What modularity is | `core/models.h`, `core/platform.h`: how one core fits two programs |
| 13 | Why modularity matters | `core/tracking.c`: a new feature in files of its own; `core/records.c`: `addStudent()` |
| 14 | Code reuse | `core/notify.c`: `sendNotice()`; `core/auth.c`: `checkLogin()` |
| 15 | How modularity and code reuse work together | `core/journey.c`: `readJourney()`, used by `terminal/roadmap.c` and by `web/c/map.c` |
| 16 | Testing, hosting and limits | `tests/test_core.c`, `tests/test_web.c` |
| 17 | Functions that work together, and the conclusion | `core/status.c`: `changesAt()`, `updateStatuses()` |

## Credit

- [QR Code generator](https://github.com/nayuki/QR-Code-generator) by Project Nayuki (MIT License), in `lib`
- [SHA-256](https://github.com/B-Con/crypto-algorithms) by Brad Conte (public domain), in `lib`
- [jsQR](https://github.com/cozmo/jsQR) by Cosmo Wolfe (Apache License 2.0), which reads the QR code in the camera picture
- [Archivo](https://github.com/Omnibus-Type/Archivo) by Omnibus-Type (SIL Open Font License), the typeface
- [Google Maps](https://developers.google.com/maps/documentation/javascript), the map on the site when there is a key. Google's [terms](https://maps.google.com/help/terms_maps/) and [privacy policy](https://policies.google.com/privacy) apply to it.
- [Leaflet](https://leafletjs.com) by Volodymyr Agafonkin and others (BSD 2-Clause License), which draws the other map
- [OpenStreetMap](https://www.openstreetmap.org/copyright) contributors, for that map and for the roads on both. The table in `core/towns.c` is made from their data, so it falls under the Open Database License. We measured the roads with [OSRM](https://project-osrm.org), on the server of FOSSGIS.
- [GeoNames](https://www.geonames.org) (CC BY 4.0), for the positions of the towns
