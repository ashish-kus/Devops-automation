const express = require("express");
const path = require("path");
const fs = require("fs");

const app = express();
const PORT = process.env.PORT || 3000;

// where the report is expected (adjust path as needed)
const REPORT_PATH = path.resolve(__dirname, "..", "docksentry_report.json");

app.use("/static", express.static(path.join(__dirname, "static")));

app.get("/api/report", (req, res) => {
  fs.readFile(REPORT_PATH, "utf8", (err, data) => {
    if (err) {
      return res
        .status(500)
        .json({ error: "Failed to read report", details: err.message });
    }
    try {
      const obj = JSON.parse(data);
      res.json(obj);
    } catch (e) {
      res.status(500).json({ error: "Invalid JSON", details: e.message });
    }
  });
});

app.get("/", (req, res) => {
  res.sendFile(path.join(__dirname, "static", "index.html"));
});

app.listen(PORT, () => {
  console.log(`DockSentry dashboard running on http://localhost:${PORT}`);
});
