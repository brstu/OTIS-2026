import { series, temperatureChart } from "./plot.mjs";

const form = document.querySelector("#settings");
const status = document.querySelector("#status");
const calculateButton = form.querySelector('button[type="submit"]');
const downloadButton = document.querySelector("#download");
const curves = document.querySelectorAll("[data-curve]");
const hidden = new Set();
const number = new Intl.NumberFormat("ru", { maximumFractionDigits: 4 });
let current;
let running = false;
let closed = false;

function setStatus(message, error = false) {
  status.textContent = message;
  status.classList.toggle("error", error);
}

function updateMode() {
  const permanent = form.elements.mode.value === "permanent";
  document.querySelector("#duration-field").hidden = permanent;
  form.elements.duration.disabled = permanent || closed;
}

function renderChart() {
  if (current) document.querySelector("#chart").innerHTML = temperatureChart(current.data, hidden);
}

function renderResults(data, settings) {
  const temporary = settings.mode === "temporary";
  current = { data, settings };
  renderChart();
  const interval = data.strength === 0 ? "Контрольный опыт без охлаждения"
    : temporary ? `Окно открыто с шага ${data.start} по ${data.end - 1}`
      : `Окно открыто с шага ${data.start} до конца опыта`;
  document.querySelector("#interval").textContent = interval;
  document.querySelector("#recovery-header").hidden = !temporary;

  const rows = data.runs.map(run => {
    const row = document.createElement("tr");
    const name = document.createElement("th");
    name.scope = "row";
    name.textContent = series[run.name].label;
    row.append(name);
    const values = [run.gains.map(v => number.format(v)).join(" / "),
                    number.format(run.baseline), number.format(run.drop)];
    if (temporary) values.push(run.recoverySteps ?? "Не успел");
    values.push(number.format(run.finalError));
    for (const value of values) row.insertCell().textContent = value;
    return row;
  });
  document.querySelector("#comparison").replaceChildren(...rows);
  document.querySelector("#metric-note").textContent = temporary
    ? "Возврат — пять шагов подряд в пределах ±0,01 от уровня до открытия. Ошибка в конце — среднее отклонение от задания за последние 20 шагов после закрытия или за все оставшиеся, если их меньше."
    : "Ошибка в конце — среднее отклонение от задания за последние 20 шагов охлаждения или за весь период охлаждения, если он короче.";
  downloadButton.disabled = false;
}

async function calculate() {
  if (running || closed) return;
  const fields = form.elements;
  const settings = {
    mode: fields.mode.value,
    setpoint: fields.setpoint.valueAsNumber,
    strength: fields.strength.valueAsNumber,
    start: fields.start.valueAsNumber,
    duration: fields.mode.value === "temporary" ? fields.duration.valueAsNumber : 0,
    steps: fields.steps.valueAsNumber,
  };
  if (settings.start >= settings.steps) {
    setStatus("Шаг открытия должен быть меньше общего числа шагов.", true);
    return;
  }
  if (settings.mode === "temporary" && settings.start + settings.duration >= settings.steps) {
    setStatus("После закрытия окна оставьте хотя бы один шаг.", true);
    return;
  }

  running = true;
  calculateButton.disabled = true;
  setStatus("Выполняется расчёт…");
  try {
    const response = await fetch("/calculate", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
      body: JSON.stringify(settings),
    });
    const data = await response.json();
    if (!response.ok) throw new Error(data.error);
    renderResults(data, settings);
    setStatus("");
  } catch (error) {
    setStatus(error instanceof TypeError ? "Нет связи с программой. Откройте ЛР4 ещё раз." : error.message, true);
  } finally {
    running = false;
    calculateButton.disabled = closed;
  }
}

function downloadCsv() {
  const { data, settings } = current;
  const lines = ["step,setpoint,cooling,p_temperature,p_control,pi_temperature,pi_control,pid_temperature,pid_control"];
  for (let step = 0; step < data.steps; step++) {
    const cooling = step >= data.start && step < data.end ? data.strength : 0;
    lines.push([step, data.setpoint, cooling, ...data.runs.flatMap(run => run.samples[step])].join(","));
  }
  const link = document.createElement("a");
  link.href = URL.createObjectURL(new Blob([lines.join("\n") + "\n"], { type: "text/csv" }));
  link.download = `lab4-${settings.mode}.csv`;
  link.click();
  setTimeout(() => URL.revokeObjectURL(link.href), 1000);
}

form.addEventListener("change", updateMode);
form.addEventListener("submit", event => {
  event.preventDefault();
  calculate();
});
for (const button of curves) {
  button.addEventListener("click", () => {
    const name = button.dataset.curve;
    if (hidden.has(name)) hidden.delete(name);
    else hidden.add(name);
    button.setAttribute("aria-pressed", String(!hidden.has(name)));
    renderChart();
  });
}
downloadButton.addEventListener("click", downloadCsv);
document.querySelector("#close").addEventListener("click", async event => {
  const button = event.currentTarget;
  try {
    const response = await fetch("/close", {
      method: "POST",
      headers: { "Content-Type": "application/json" },
    });
    if (!response.ok) throw new Error();
    closed = true;
    for (const element of form.elements) element.disabled = true;
    button.disabled = true;
    setStatus("Программа завершена. Эту вкладку можно закрыть.");
  } catch {
    setStatus("Нет связи с программой.", true);
  }
});
updateMode();
if (form.checkValidity()) calculate();
