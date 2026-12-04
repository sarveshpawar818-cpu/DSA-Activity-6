/*
 * Game 8: Ticket Counter (Answer to Sell) - Web Edition
 * Data structures: Queue (FIFO circular array) + Array (question bank)
 */

const TOTAL_CUSTOMERS = 15;
const MAX_QUEUE = 6;
const MAX_LIVES = 3;
const ANGER_MAX = 100;
const ANGER_WRONG_PENALTY = 25;
const ANGER_PER_SEC = 5.5;

/* ---------------- Data Structure 1: Question Bank (Array) ---------------- */
const bank = [
  { topic: "Queue", text: "Which principle does a standard Queue follow?",
    options: ["LIFO (Last In First Out)", "FIFO (First In First Out)", "Random Access", "Priority Only"], correct: 1 },
  { topic: "Queue", text: "Where are new elements added in a Queue?",
    options: ["At the Front", "In the Middle", "At the Rear", "At Index 0 Always"], correct: 2 },
  { topic: "Queue", text: "Removing an element from the front of a Queue is called:",
    options: ["Push", "Pop", "Enqueue", "Dequeue"], correct: 3 },
  { topic: "Queue", text: "Time complexity of enqueue/dequeue in a circular array queue?",
    options: ["O(1)", "O(log n)", "O(n)", "O(n^2)"], correct: 0 },
  { topic: "Stack", text: "Which principle does a Stack follow?",
    options: ["FIFO", "LIFO", "LILO", "Sorted Order"], correct: 1 },
  { topic: "Stack", text: "Which data structure is used for function call recursion?",
    options: ["Queue", "Stack", "Hash Table", "Graph"], correct: 1 },
  { topic: "Stack", text: "What happens when you Pop from an empty Stack?",
    options: ["Overflow", "Underflow", "Segmentation", "Rotation"], correct: 1 },
  { topic: "Array", text: "Time complexity to access arr[i] by index in an Array?",
    options: ["O(n)", "O(log n)", "O(1)", "O(n log n)"], correct: 2 },
  { topic: "Array", text: "Elements in an array are stored in:",
    options: ["Random heap blocks", "Contiguous memory", "Linked nodes", "Tree levels"], correct: 1 },
  { topic: "Array", text: "Worst-case time to insert at index 0 of a size-n array?",
    options: ["O(1)", "O(log n)", "O(n)", "O(n^2)"], correct: 2 },
  { topic: "Sorting", text: "Which sorting algorithm has O(n log n) worst-case time?",
    options: ["Bubble Sort", "Insertion Sort", "Merge Sort", "Selection Sort"], correct: 2 },
  { topic: "Sorting", text: "Which sort repeatedly swaps adjacent out-of-order elements?",
    options: ["Bubble Sort", "Quick Sort", "Heap Sort", "Radix Sort"], correct: 0 },
  { topic: "Sorting", text: "Average time complexity of Quick Sort?",
    options: ["O(n)", "O(n log n)", "O(n^2)", "O(log n)"], correct: 1 },
  { topic: "Searching", text: "Binary Search requires the array to be:",
    options: ["Circular", "Sorted", "Reversed", "Prime-sized"], correct: 1 },
  { topic: "Searching", text: "Time complexity of Binary Search on n elements?",
    options: ["O(1)", "O(log n)", "O(n)", "O(n log n)"], correct: 1 },
  { topic: "Linked List", text: "Each node in a singly linked list stores data and:",
    options: ["Two indices", "Next pointer", "Parent pointer", "Hash key"], correct: 1 },
  { topic: "Linked List", text: "Inserting at the head of a linked list takes:",
    options: ["O(1)", "O(log n)", "O(n)", "O(n^2)"], correct: 0 },
  { topic: "Tree", text: "In a Binary Search Tree, left child values are:",
    options: ["Greater than root", "Equal to root", "Less than root", "Random"], correct: 2 },
  { topic: "Tree", text: "Which traversal visits Left -> Root -> Right?",
    options: ["Preorder", "Inorder", "Postorder", "Level-order"], correct: 1 },
  { topic: "Tree", text: "Level-order traversal of a tree uses which structure?",
    options: ["Stack", "Queue", "Array only", "Matrix"], correct: 1 },
  { topic: "Hashing", text: "Average lookup time in a well-sized Hash Table?",
    options: ["O(1)", "O(log n)", "O(n)", "O(n^2)"], correct: 0 },
  { topic: "Graph", text: "Breadth-First Search (BFS) uses which data structure?",
    options: ["Stack", "Queue", "Heap", "Trie"], correct: 1 },
  { topic: "Graph", text: "Depth-First Search (DFS) uses which data structure?",
    options: ["Queue", "Stack", "Circular Buffer", "B-Tree"], correct: 1 }
];

/* ---------------- Data Structure 2: Customer Queue (FIFO) ---------------- */
class Queue {
  constructor(capacity) {
    this.capacity = capacity;
    this.items = new Array(capacity).fill(null);
    this.front = 0;
    this.rear = 0;
    this.count = 0;
  }

  isEmpty() { return this.count === 0; }
  isFull()  { return this.count === this.capacity; }

  enqueue(customer) {
    if (this.isFull()) return false;
    this.items[this.rear] = customer;
    this.rear = (this.rear + 1) % this.capacity;
    this.count++;
    return true;
  }

  dequeue() {
    if (this.isEmpty()) return null;
    const item = this.items[this.front];
    this.items[this.front] = null;
    this.front = (this.front + 1) % this.capacity;
    this.count--;
    return item;
  }

  peek() {
    return this.isEmpty() ? null : this.items[this.front];
  }

  at(offset) {
    if (offset < 0 || offset >= this.count) return null;
    return this.items[(this.front + offset) % this.capacity];
  }
}

const customerNames = [
  "Aarav", "Maya", "Leo", "Zara", "Noah",
  "Diya", "Sam", "Nina", "Omar", "Eva",
  "Kian", "Lia", "Rey", "Tara", "Max"
];

const shirtColors = ["#38bdf8", "#a855f7", "#ec4899", "#10b981", "#f97316", "#eab308"];

/* ---------------- DOM References ---------------- */
const elLives = document.getElementById("hud-lives");
const elScore = document.getElementById("hud-score");
const elSold = document.getElementById("hud-sold");
const elSoldFill = document.getElementById("sold-fill");
const elTime = document.getElementById("hud-time");
const elStart = document.getElementById("screen-start");
const elEnd = document.getElementById("screen-end");
const elBubble = document.getElementById("speech-bubble");
const elQCustomer = document.getElementById("q-customer");
const elQTopic = document.getElementById("q-topic");
const elQText = document.getElementById("q-text");
const elAnsBtns = Array.from(document.querySelectorAll(".ans-btn"));
const elQueueLane = document.getElementById("queue-lane");
const elQStatus = document.getElementById("q-status");
const elQVSlots = document.getElementById("qv-slots");
const elFeedback = document.getElementById("feedback-msg");
const elToast = document.getElementById("leaving-toast");

/* ---------------- Game State ---------------- */
let state = "START";
let line = new Queue(MAX_QUEUE);
let lives = MAX_LIVES;
let score = 0;
let sold = 0;
let spawned = 0;
let resolved = 0;
let elapsed = 0;
let spawnTimer = 0;
let lastTime = 0;
let rafId = null;

let qOrder = [];
let qCursor = 0;

function shuffleQuestions() {
  qOrder = bank.map((_, i) => i);
  for (let i = qOrder.length - 1; i > 0; i--) {
    const j = Math.floor(Math.random() * (i + 1));
    [qOrder[i], qOrder[j]] = [qOrder[j], qOrder[i]];
  }
  qCursor = 0;
}

function nextQuestionIndex() {
  if (qCursor >= qOrder.length) shuffleQuestions();
  return qOrder[qCursor++];
}

function spawnCustomer() {
  if (spawned >= TOTAL_CUSTOMERS || line.isFull()) return;
  const c = {
    id: spawned + 1,
    name: customerNames[spawned % customerNames.length],
    shirt: shirtColors[spawned % shirtColors.length],
    anger: 0,
    qIdx: nextQuestionIndex(),
    eliminated: [false, false, false, false]
  };
  if (line.enqueue(c)) {
    spawned++;
  }
}

function buildAvatarSVG(shirt, anger) {
  let mouth = `<path d="M27 30q5 4 10 0" stroke="#0f172a" stroke-width="2.2" fill="none" stroke-linecap="round"/>`;
  let brows = "";
  let extra = "";
  let faceColor = "#fde68a";

  if (anger >= 70) {
    faceColor = "#fca5a5";
    mouth = `<path d="M26 33q6-5 12 0" stroke="#7f1d1d" stroke-width="2.4" fill="none" stroke-linecap="round"/>`;
    brows = `<path d="M23 19l6 3M41 19l-6 3" stroke="#7f1d1d" stroke-width="2.2" stroke-linecap="round"/>`;
    extra = `<circle cx="48" cy="14" r="3" fill="#ef4444"/><circle cx="16" cy="14" r="2.5" fill="#ef4444"/>`;
  } else if (anger >= 40) {
    mouth = `<line x1="27" y1="31" x2="37" y2="31" stroke="#0f172a" stroke-width="2.2" stroke-linecap="round"/>`;
    brows = `<path d="M24 20h5M35 20h5" stroke="#0f172a" stroke-width="1.8" stroke-linecap="round"/>`;
  }

  return `
    <svg class="avatar-svg" viewBox="0 0 64 60" width="54" height="50">
      ${extra}
      <circle cx="32" cy="24" r="14" fill="${faceColor}"/>
      <path d="M18 21c2-11 26-11 28 0" fill="#1e293b"/>
      ${brows}
      <circle cx="27" cy="24" r="2.2" fill="#0f172a"/>
      <circle cx="37" cy="24" r="2.2" fill="#0f172a"/>
      ${mouth}
      <path d="M14 58c0-11 8-17 18-17s18 6 18 17" fill="${shirt}"/>
    </svg>
  `;
}

function showToast(text, isHappy) {
  elToast.textContent = text;
  elToast.className = `leaving-toast ${isHappy ? "happy" : "angry"}`;
  void elToast.offsetWidth;
}

function setFeedback(text, kind = "") {
  elFeedback.textContent = text;
  elFeedback.className = `feedback-msg ${kind}`;
}

function formatTime(sec) {
  const m = Math.floor(sec / 60);
  const s = Math.floor(sec % 60);
  return `${m}:${String(s).padStart(2, "0")}`;
}

function startGame() {
  state = "PLAYING";
  line = new Queue(MAX_QUEUE);
  lives = MAX_LIVES;
  score = 0;
  sold = 0;
  spawned = 0;
  resolved = 0;
  elapsed = 0;
  spawnTimer = 1.6;
  shuffleQuestions();

  for (let i = 0; i < 4; i++) spawnCustomer();

  elStart.classList.add("hidden");
  elEnd.classList.add("hidden");
  elToast.classList.add("hidden");
  setFeedback("Press 1–4 or click an answer");

  renderQueueCards();
  renderQueueVisualizer();
  renderQuestion();
  renderHUD();

  lastTime = performance.now();
  if (rafId) cancelAnimationFrame(rafId);
  rafId = requestAnimationFrame(loop);
}

function finishCustomer(soldTicket) {
  const served = line.dequeue();
  if (!served) return;
  resolved++;

  if (soldTicket) {
    const bonus = Math.max(5, Math.floor((ANGER_MAX - served.anger) * 0.5));
    const pts = 10 + bonus;
    score += pts;
    sold++;
    setFeedback(`Ticket SOLD to ${served.name}! +${pts} pts (Dequeue FRONT)`, "good");
    showToast(`🎟️ ${served.name} bought a ticket! +${pts}`, true);
  } else {
    lives--;
    setFeedback(`${served.name} left ANGRY! -1 Life (Dequeue FRONT)`, "bad");
    showToast(`😡 ${served.name} left angry! -1 ♥`, false);
  }

  if (line.isEmpty() && spawned < TOTAL_CUSTOMERS) {
    spawnCustomer();
  }

  if (lives <= 0) {
    endGame(false);
  } else if (resolved >= TOTAL_CUSTOMERS) {
    endGame(true);
  } else {
    renderQueueCards();
    renderQueueVisualizer();
    renderQuestion();
  }
  renderHUD();
}

function handleAnswer(choice) {
  if (state !== "PLAYING") return;
  const front = line.peek();
  if (!front || front.eliminated[choice]) return;

  const q = bank[front.qIdx];
  if (choice === q.correct) {
    finishCustomer(true);
  } else {
    front.eliminated[choice] = true;
    front.anger = Math.min(ANGER_MAX, front.anger + ANGER_WRONG_PENALTY);
    setFeedback(`Wrong answer! ${front.name}'s anger jumped +${ANGER_WRONG_PENALTY}%`, "bad");
    elBubble.classList.remove("shake");
    void elBubble.offsetWidth;
    elBubble.classList.add("shake");

    renderQuestion();
    updateAngerBars();
    if (front.anger >= ANGER_MAX) {
      finishCustomer(false);
    }
  }
}

function endGame(won) {
  state = won ? "WIN" : "GAMEOVER";
  if (rafId) cancelAnimationFrame(rafId);

  document.getElementById("end-title").textContent = won
    ? "🎉 All Customers Served! You Win!"
    : "💔 Out of Lives! Game Over!";
  document.getElementById("end-subtitle").textContent = won
    ? "Great job keeping the theatre queue moving!"
    : "The queue got too angry — try again!";
  document.getElementById("end-sold").textContent = `${sold} / ${TOTAL_CUSTOMERS}`;
  document.getElementById("end-lives").textContent = `${lives} / ${MAX_LIVES}`;
  document.getElementById("end-score").textContent = score;
  document.getElementById("end-time").textContent = formatTime(elapsed);

  renderQueueVisualizer();
  elEnd.classList.remove("hidden");
}

function renderHUD() {
  elLives.textContent = "♥".repeat(lives) + "♡".repeat(MAX_LIVES - lives);
  elScore.textContent = score;
  elSold.textContent = `${sold} / ${TOTAL_CUSTOMERS}`;
  elSoldFill.style.width = `${(sold / TOTAL_CUSTOMERS) * 100}%`;
  elTime.textContent = formatTime(elapsed);
  elQStatus.textContent = `Count: ${line.count} / ${MAX_QUEUE} • Remaining: ${TOTAL_CUSTOMERS - resolved}`;
}

function renderQuestion() {
  const front = line.peek();
  if (!front) return;
  const q = bank[front.qIdx];
  elQCustomer.textContent = `${front.name} asks:`;
  elQTopic.textContent = q.topic;
  elQText.textContent = q.text;

  elAnsBtns.forEach((btn, i) => {
    btn.querySelector(".ans-text").textContent = q.options[i];
    btn.classList.toggle("wrong", front.eliminated[i]);
    btn.disabled = front.eliminated[i];
  });
}

function renderQueueCards() {
  elQueueLane.innerHTML = "";
  for (let i = 0; i < line.count; i++) {
    const c = line.at(i);
    const card = document.createElement("div");
    card.className = `customer-card${i === 0 ? " is-front" : ""}`;
    card.dataset.mood = "calm";

    let ptrHtml = "";
    if (i === 0 && i === line.count - 1) {
      ptrHtml = `<span class="ptr-tag ptr-both">FRONT / REAR</span>`;
    } else if (i === 0) {
      ptrHtml = `<span class="ptr-tag ptr-front">FRONT</span>`;
    } else if (i === line.count - 1) {
      ptrHtml = `<span class="ptr-tag ptr-rear">REAR</span>`;
    }

    card.innerHTML = `
      <div class="anger-wrap"><div class="anger-fill"></div></div>
      <div class="avatar-host">${buildAvatarSVG(c.shirt, c.anger)}</div>
      <div class="cust-name">${c.name}</div>
      ${ptrHtml}
    `;
    elQueueLane.appendChild(card);
  }
  updateAngerBars();
}

function renderQueueVisualizer() {
  elQVSlots.innerHTML = "";
  for (let idx = 0; idx < MAX_QUEUE; idx++) {
    const c = line.items[idx];
    const isFront = !line.isEmpty() && idx === line.front;
    const isRearNext = idx === line.rear;

    const slot = document.createElement("div");
    slot.className = `qv-slot${c ? " occupied" : ""}${isFront ? " slot-front" : ""}`;

    let tag = `[${idx}]`;
    if (isFront) tag += " FRONT";
    else if (isRearNext && !line.isFull()) tag += " REAR";

    slot.innerHTML = `
      <span class="qv-idx">${tag}</span>
      <span class="qv-name">${c ? c.name : "empty"}</span>
    `;
    elQVSlots.appendChild(slot);
  }
}

function updateAngerBars() {
  const cards = elQueueLane.querySelectorAll(".customer-card");
  cards.forEach((card, i) => {
    const c = line.at(i);
    if (!c) return;
    const fill = card.querySelector(".anger-fill");
    const pct = Math.min(100, Math.max(0, c.anger));
    fill.style.width = `${pct}%`;

    const mood = pct >= 70 ? "angry" : pct >= 40 ? "worried" : "calm";
    if (card.dataset.mood !== mood) {
      card.dataset.mood = mood;
      card.querySelector(".avatar-host").innerHTML = buildAvatarSVG(c.shirt, c.anger);
    }

    fill.style.backgroundColor = pct >= 70 ? "#ef4444" : pct >= 40 ? "#facc15" : "#22c55e";
  });
}

function loop(now) {
  if (state !== "PLAYING") return;
  const dt = Math.min(0.2, (now - lastTime) / 1000);
  lastTime = now;
  elapsed += dt;

  if (spawned < TOTAL_CUSTOMERS && !line.isFull()) {
    spawnTimer -= dt;
    if (spawnTimer <= 0) {
      spawnCustomer();
      spawnTimer = 2.2;
      renderQueueCards();
      renderQueueVisualizer();
    }
  }

  const front = line.peek();
  if (front) {
    front.anger += ANGER_PER_SEC * dt;
    updateAngerBars();
    if (front.anger >= ANGER_MAX) {
      front.anger = ANGER_MAX;
      finishCustomer(false);
    }
  }

  renderHUD();
  if (state === "PLAYING") {
    rafId = requestAnimationFrame(loop);
  }
}

/* ---------------- Event Listeners ---------------- */
document.getElementById("btn-start").addEventListener("click", startGame);
document.getElementById("btn-restart").addEventListener("click", startGame);

elAnsBtns.forEach((btn) => {
  btn.addEventListener("click", () => handleAnswer(Number(btn.dataset.idx)));
});

window.addEventListener("keydown", (e) => {
  if (state === "START" && e.key === "Enter") {
    startGame();
  } else if (state === "PLAYING" && e.key >= "1" && e.key <= "4") {
    handleAnswer(Number(e.key) - 1);
  } else if ((state === "WIN" || state === "GAMEOVER") && (e.key === "r" || e.key === "R")) {
    startGame();
  }
});
