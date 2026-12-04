GAME 8 : TICKET COUNTER (Answer to Sell)  -  written in C
=========================================================
Data structures : Queue (FIFO, circular array)  +  Array (question bank)

HOW TO COMPILE & RUN
--------------------
Windows (MinGW / UCRT64 / gcc):
    gcc -O2 -Wall -o ticket_counter.exe ticket_counter.c
    ticket_counter.exe
    (Run in Windows Terminal, PowerShell, or CMD on Windows 10+ for ANSI colors.)

Linux / macOS:
    gcc -O2 -Wall -o ticket_counter ticket_counter.c
    ./ticket_counter

HOW TO PLAY
-----------
- Press ENTER on the title screen to start.
- The FRONT customer asks a DSA question in a speech bubble.
- Press 1, 2, 3, or 4 to choose an answer.
- Correct answer -> Ticket sold (+points, faster = more bonus), customer dequeued.
- Wrong answer   -> Anger meter jumps +25% (option crossed out); try again!
- Time passing   -> Front customer's anger meter rises every second.
- Meter reaches 100% -> Customer leaves angry, dequeued, you lose 1 life.
- 3 lives. Serve all 15 customers to WIN. 0 lives -> GAME OVER.
- Press Q to quit, or R on the final screen to play again.
