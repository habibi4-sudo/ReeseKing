// OCR Audio - getFreeLicense  (Base44 backend function)
// Your FREE DOWNLOAD button calls this with { email, name }.
// It creates the person's lifetime OCR Audio license (OCRA-XXXX-XXXX-XXXX), saves it, emails it and returns it.
// One license per email, and it unlocks EVERY OCR Audio plugin. Asking again with the same email returns the same key.
import { createClientFromRequest } from "npm:@base44/sdk@0.8.54";
import { secrets } from "base44:runtime";

const ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // no 0/O or 1/I mix-ups
const DOWNLOAD_PAGE = "";                              // optional: link put in the email, e.g. "https://yoursite.com/downloads"

function makeKey() {
  const bytes = new Uint8Array(12);
  crypto.getRandomValues(bytes);
  const chars = Array.from(bytes, (b) => ALPHABET[b % 32]).join("");
  return "OCRA-" + chars.slice(0, 4) + "-" + chars.slice(4, 8) + "-" + chars.slice(8, 12);
}

// ---- too many tries -------------------------------------------------------------------------------------------------
// Every refused activation and every key request leaves a row in OcrAttempt (the address only as a hash), so you can see abuse
// under Data -> OcrAttempt. If that table is missing, licenses keep working, just without this protection.
const HOUR = 3600000;

async function visitor(req) {
  const ip = req.headers.get("cf-connecting-ip") || req.headers.get("x-real-ip") || (req.headers.get("x-forwarded-for") || "").split(",").pop().trim();
  if (!ip) return "";
  const salt = secrets.get("OCRA_PRIVATE_KEY") || "ocr";
  const sum = await crypto.subtle.digest("SHA-256", new TextEncoder().encode(ip + "|" + salt));
  return Array.from(new Uint8Array(sum).slice(0, 12), (b) => b.toString(16).padStart(2, "0")).join("");
}

async function tooMany(base44, who, kind, most) {
  if (!who) return false;
  try {
    const recent = await base44.asServiceRole.entities.OcrAttempt.filter({ who, kind, at: { $gt: Date.now() - HOUR } }, "-at", most);
    return recent.length >= most;
  } catch (_) { return false; }
}

async function note(base44, who, kind, reason, license_key = "", machine_id = "") {
  try {
    const log = base44.asServiceRole.entities.OcrAttempt;
    await log.create({ who, kind, reason, license_key, machine_id, at: Date.now() });
    if (Math.random() < 0.02) await log.deleteMany({ at: { $lt: Date.now() - 90 * 24 * HOUR } });      // forgets after 90 days
  } catch (_) { /* never in the way of a customer */ }
}

// CORS, so the drag-and-drop HTML widget works inside a Base44 "Embed" block (or any other page)
const CORS = { "Access-Control-Allow-Origin": "*", "Access-Control-Allow-Methods": "POST, OPTIONS",
               "Access-Control-Allow-Headers": "Content-Type" };
const reply = (obj, status = 200) => Response.json(obj, { status, headers: CORS });

export default async function (req) {
  if (req.method === "OPTIONS") return new Response(null, { status: 204, headers: CORS });
  if (req.method !== "POST") return reply({ ok: false, message: "POST only" }, 405);
  let body;
  try { body = await req.json(); } catch { return reply({ ok: false, message: "Bad request" }, 400); }

  const email = String(body.email ?? "").trim().toLowerCase();
  const name = String(body.name ?? "").trim().slice(0, 100);
  if (!/^[^@\s]{1,64}@[^@\s]+\.[^@\s]{2,}$/.test(email))
    return reply({ ok: false, message: "Please enter a valid email address." }, 400);

  const base44 = createClientFromRequest(req);
  const who = await visitor(req);
  if (await tooMany(base44, who, "issue", 10)) return reply({ ok: false, message: "Too many requests. Please wait an hour and try again." }, 429);
  await note(base44, who, "issue", "asked");
  const db = base44.asServiceRole.entities.OcrLicense;

  const existing = await db.filter({ email });
  let license = existing.find((l) => !l.revoked);
  let isNew = false;
  if (!license) {
    let key = makeKey();
    for (let i = 0; i < 5 && (await db.filter({ license_key: key })).length > 0; i++) key = makeKey();
    license = await db.create({ license_key: key, email, name, machine_id: "", machine_name: "", activations: 0, revoked: false });
    isNew = true;
    // A double click makes two at once: everybody keeps the oldest, the extra ones go
    const all = (await db.filter({ email })).filter((l) => !l.revoked).sort((x, y) => String(x.created_date).localeCompare(String(y.created_date)) || String(x.id).localeCompare(String(y.id)));
    if (all.length > 1 && all[0].id !== license.id) { await db.delete(license.id); license = all[0]; isNew = false; }
  }

  let emailed = false;
  try {
    await base44.asServiceRole.integrations.Core.SendEmail({
      to: email,
      subject: "Your OCR Audio license key",
      body:
        `Hi${name ? " " + name : ""},\n\n` +
        `Your lifetime OCR Audio license:\n\n    ${license.license_key}\n\n` +
        `It unlocks every OCR Audio plugin, forever, on one computer.\n` +
        `Open the plugin, click the license badge, paste the key and press Activate.\n\n` +
        (DOWNLOAD_PAGE ? `Downloads: ${DOWNLOAD_PAGE}\n\n` : "") +
        `Keep this email - it's your proof of license.\n\n- OCR Audio`,
    });
    emailed = true;
  } catch (_) { /* the key is still shown on the page */ }

  return reply({ ok: true, license_key: license.license_key, new: isNew, emailed });
}
