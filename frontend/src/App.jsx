import { useState, useEffect } from "react";

const API_URL = "http://127.0.0.1:8080/api";

export default function App() {
  const [form, setForm] = useState({
    weight: 80,
    gender: "male",
    volume_ml: 330,
    abv: 4.7,
    hours: 1.0,
  });

  const [result, setResult] = useState(null);
  const [history, setHistory] = useState([]);
  const [error, setError] = useState("");

  const fetchHistory = async () => {
    try {
      const res = await fetch(`${API_URL}/history`);
      const data = await res.json();
      setHistory(data);
    } catch {
      setError("Yhteyttä C++-palvelimeen ei saatu.");
    }
  };

  useEffect(() => {
    fetchHistory();
  }, []);

  const handleCalculate = async (e) => {
    e.preventDefault();
    setError("");

    try {
      const res = await fetch(`${API_URL}/calculate`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify({
          weight: Number(form.weight),
          gender: form.gender,
          volume_ml: Number(form.volume_ml),
          abv: Number(form.abv),
          hours: Number(form.hours),
        }),
      });

      const data = await res.json();
      if (!res.ok) {
        setError(data.error || "Laskenta epäonnistui");
        return;
      }

      setResult(data);
      fetchHistory();
    } catch {
      setError("Virhe lähetettäessä tietoja palvelimelle.");
    }
  };

  const setPresetDrink = (volume_ml, abv) => {
    setForm((prev) => ({ ...prev, volume_ml, abv }));
  };

  return (
      <div style={{ maxWidth: 600, margin: "2rem auto", fontFamily: "sans-serif", padding: "0 1rem" }}>
        <h1>Promillelaskuri</h1>

        <div style={{ display: "flex", gap: "0.5rem", marginBottom: "1rem" }}>
          <button type="button" onClick={() => setPresetDrink(330, 4.7)}>Olut (0,33 l / 4,7%)</button>
          <button type="button" onClick={() => setPresetDrink(120, 12.5)}>Viini (12 cl / 12,5%)</button>
          <button type="button" onClick={() => setPresetDrink(40, 40.0)}>Väkevä (4 cl / 40%)</button>
        </div>

        <form onSubmit={handleCalculate} style={{ display: "grid", gap: "0.75rem" }}>
          <label>
            Paino (kg):
            <input
                type="number"
                value={form.weight}
                onChange={(e) => setForm({ ...form, weight: e.target.value })}
                required
            />
          </label>

          <label>
            Sukupuoli:
            <select
                value={form.gender}
                onChange={(e) => setForm({ ...form, gender: e.target.value })}
            >
              <option value="male">Mies</option>
              <option value="female">Nainen</option>
            </select>
          </label>

          <label>
            Juoman määrä yhteensä (ml):
            <input
                type="number"
                value={form.volume_ml}
                onChange={(e) => setForm({ ...form, volume_ml: e.target.value })}
                required
            />
          </label>

          <label>
            Alkoholiprosentti (%):
            <input
                type="number"
                step="0.1"
                value={form.abv}
                onChange={(e) => setForm({ ...form, abv: e.target.value })}
                required
            />
          </label>

          <label>
            Kulunut aika aloituksesta (tuntia):
            <input
                type="number"
                step="0.5"
                value={form.hours}
                onChange={(e) => setForm({ ...form, hours: e.target.value })}
                required
            />
          </label>

          <button type="submit" style={{ padding: "0.6rem", fontWeight: "bold" }}>
            Laske ja tallenna
          </button>
        </form>

        {error && <p style={{ color: "crimson" }}>{error}</p>}

        {result && (
            <div style={{ marginTop: "1.5rem", padding: "1rem", border: "1px solid #ccc", borderRadius: 8 }}>
              <h2>Arvioitu tulos: {result.bac.toFixed(2)} ‰</h2>
              <p>Puhdasta alkoholia: {result.alcohol_grams} g</p>
              <p>Huippuarvo ilman palamista: {result.peak_bac.toFixed(2)} ‰</p>
              <p>Arvioitu palamisaika (0,00 ‰): {result.hours_to_sober} tuntia</p>
              <small>Huom: Tulos on suuntaa-antava matemaattinen arvio, ei ajokunnon mittari.</small>
            </div>
        )}

        <h3 style={{ marginTop: "2rem" }}>Tallennettu historia (SQLite)</h3>
        <ul>
          {history.map((item) => (
              <li key={item.id}>
                <strong>{item.bac.toFixed(2)} ‰</strong> — {item.volume_ml} ml ({item.abv}%),{" "}
                {item.weight} kg ({item.gender === "male" ? "mies" : "nainen"}), aika {item.hours} h
              </li>
          ))}
        </ul>
      </div>
  );
}