export const series = {
  P: { label: "П", color: "#9b3b22", dash: "" },
  PI: { label: "ПИ", color: "#17637b", dash: "" },
  PID: { label: "ПИД", color: "#553893", dash: "5 4" },
};

export function temperatureChart(data, hidden = new Set()) {
  const width = 760;
  const height = 328;
  const left = 64;
  const top = 14;
  const right = 738;
  const bottom = 282;
  const values = data.runs.flatMap(run => run.samples.map(sample => sample[0]));
  const low = Math.min(0, ...values);
  const high = Math.max(data.setpoint, ...values);
  const margin = (high - low) * 0.06;
  const yMin = low - margin;
  const yMax = high + margin;
  const x = step => left + step * (right - left) / (data.steps - 1);
  const y = value => bottom - (value - yMin) * (bottom - top) / (yMax - yMin);
  const n = value => value.toFixed(2);
  const text = (hx, hy, label, align = "middle") =>
    `<text x="${n(hx)}" y="${n(hy)}" text-anchor="${align}">${label}</text>`;
  const line = (x1, y1, x2, y2, stroke, dash = "") =>
    `<line x1="${n(x1)}" y1="${n(y1)}" x2="${n(x2)}" y2="${n(y2)}" stroke="${stroke}" stroke-dasharray="${dash}"/>`;

  const marks = [];
  if (data.strength > 0) {
    const start = x(data.start);
    const end = x(Math.min(data.end, data.steps - 1));
    marks.push(`<rect x="${n(start)}" y="${top}" width="${n(Math.max(1, end - start))}" height="${bottom - top}" fill="#f7e7c7"/>`);
  }

  for (let tick = 0; tick <= 4; tick++) {
    const value = low + tick * (high - low) / 4;
    marks.push(line(left, y(value), right, y(value), "#e0e6ee"));
    marks.push(text(left - 8, y(value) + 4, n(value).replace(".", ","), "end"));
  }
  for (let tick = 0; tick <= 5; tick++) {
    const step = Math.round(tick * (data.steps - 1) / 5);
    marks.push(line(x(step), bottom, x(step), bottom + 5, "#91a0b0"));
    marks.push(text(x(step), bottom + 21, step));
  }
  marks.push(line(left, top, left, bottom, "#91a0b0"));
  marks.push(line(left, bottom, right, bottom, "#91a0b0"));
  marks.push(line(left, y(data.setpoint), right, y(data.setpoint), "#5d6778", "6 4"));

  for (const run of data.runs) {
    if (hidden.has(run.name)) continue;
    const style = series[run.name];
    const points = run.samples.map(([temperature], step) => `${n(x(step))},${n(y(temperature))}`).join(" ");
    marks.push(`<polyline points="${points}" fill="none" stroke="${style.color}" stroke-width="2.4" stroke-dasharray="${style.dash}" stroke-linejoin="round"/>`);
  }
  marks.push(text((left + right) / 2, height - 5, "Шаг моделирования"));
  marks.push('<text transform="translate(15 148) rotate(-90)" text-anchor="middle">Температура</text>');

  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${width} ${height}" role="img" aria-label="Изменение температуры по шагам">
<rect width="${width}" height="${height}" fill="white"/>
<g fill="#4d5e71" font-family="system-ui, sans-serif" font-size="12">${marks.join("\n")}</g>
</svg>`;
}
