// 検証結果の一覧を、見出しのクリックで並べ替え、入力した語で絞り込む。
(() => {
  const table = document.getElementById("results-table");
  const input = document.getElementById("results-filter-input");
  const count = document.getElementById("results-filter-count");
  if (!table || !input || !count) return;

  const body = table.tBodies[0];
  const rows = [...body.rows];
  const names = new Map(
    rows.map((row) => [row, row.cells[1].dataset.value.toLowerCase()]),
  );

  const compare = (a, b) => {
    const [x, y] = [Number(a), Number(b)];
    if (!Number.isNaN(x) && !Number.isNaN(y)) return x - y;
    return a.localeCompare(b, "en", { numeric: true });
  };

  const sort = (header, direction) => {
    const column = header.cellIndex;
    const sign = direction === "ascending" ? 1 : -1;
    const value = (row) => row.cells[column].dataset.value;
    // 計測の無い行は、向きによらず末尾に置く。
    rows.sort((a, b) => {
      const [x, y] = [value(a), value(b)];
      if (x === "" || y === "") return (x === "") - (y === "");
      return sign * compare(x, y);
    });
    body.append(...rows);
    for (const other of table.tHead.rows[0].cells) other.removeAttribute("aria-sort");
    header.setAttribute("aria-sort", direction);
  };

  for (const button of table.tHead.querySelectorAll("button")) {
    const header = button.closest("th");
    const first = button.dataset.first || "ascending";
    const second = first === "ascending" ? "descending" : "ascending";
    button.addEventListener("click", () => {
      sort(header, header.getAttribute("aria-sort") === first ? second : first);
    });
  }

  const filter = () => {
    const words = input.value.toLowerCase().split(/\s+/).filter(Boolean);
    let shown = 0;
    for (const row of rows) {
      row.hidden = !words.every((word) => names.get(row).includes(word));
      if (!row.hidden) shown += 1;
    }
    count.textContent = words.length === 0 ? "" : `${shown} / ${rows.length} 件`;
  };

  input.addEventListener("input", filter);
  // 戻る操作でブラウザが入力を復元したときも、表示をそろえる。
  window.addEventListener("pageshow", filter);
})();
