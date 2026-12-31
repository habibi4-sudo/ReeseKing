// OCR Audio - activateLicense  (Base44 backend function, called by the plugins themselves)
// Body: { license_key, machine_id, machine_name, product }
// The first computer that activates a key owns it forever. Any other computer is refused.
// Two computers at the same moment: the database picks one (see "The claim"), the other is refused.
// Returns a token signed with YOUR private key; plugins only accept tokens signed by that key.
//
// Secret needed (Dashboard -> Secrets):  OCRA_PRIVATE_KEY  = the private key from tools/OCR-License-Keys.html
import { createClientFromRequest } from "npm:@base44/sdk@0.8.54";
import { secrets } from "base44:runtime";

function b64url(bytes) {
  let s = "";
  for (const b of bytes) s += String.fromCharCode(b);
  return btoa(s).replace(/\+/g, "-").replace(/\//g, "_").replace(/=+$/, "");
}

async function signToken(payload, privateKeyText) {
  const b64 = String(privateKeyText).replace(/-----[^-]+-----/g, "").replace(/\s+/g, "");
  const der = Uint8Array.from(atob(b64), (c) => c.charCodeAt(0));
  const key = await crypto.subtle.importKey("pkcs8", der, { name: "RSASSA-PKCS1-v1_5", hash: "SHA-256" }, false, ["sign"]);
  const body = b64url(new TextEncoder().encode(JSON.stringify(payload)));
  const sig = new Uint8Array(await crypto.subtle.sign("RSASSA-PKCS1-v1_5", key, new TextEncoder().encode(body)));
  return body + "." + b64url(sig);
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

function fail(status, error, message) {
  return Response.json({ ok: false, error, message }, { status });
}

export default async function (req) {
  if (req.method !== "POST") return fail(405, "bad_request", "POST only");
  let body;
  try { body = await req.json(); } catch { return fail(400, "bad_request", "Bad request"); }

  const key = String(body.license_key ?? "").trim().toUpperCase();
  const machine = String(body.machine_id ?? "").trim().toLowerCase();
  const machineName = String(body.machine_name ?? "").trim().slice(0, 100);
  const product = String(body.product ?? "").trim().toLowerCase().slice(0, 40);
  if (!/^OCRA-[A-Z0-9]{4}-[A-Z0-9]{4}-[A-Z0-9]{4}$/.test(key)) return fail(400, "bad_key", "License keys look like OCRA-XXXX-XXXX-XXXX.");
  if (!/^[0-9a-f]{16,128}$/.test(machine)) return fail(400, "bad_machine", "Invalid computer ID.");

  const privateKey = secrets.get("OCRA_PRIVATE_KEY");
  if (!privateKey) return fail(500, "not_configured", "The OCR Audio license system isn't set up yet.");

  const base44 = createClientFromRequest(req);
  const who = await visitor(req);
  if (await tooMany(base44, who, "activate", 20)) return fail(429, "rate_limited", "Too many attempts. Please wait an hour and try again.");
  const refuse = async (status, error, message) => { await note(base44, who, "activate", error, key, machine); return fail(status, error, message); };
  const taken = () => refuse(409, "already_used", "This license is already activated on another computer. Each license works on one computer only.");

  const db = base44.asServiceRole.entities.OcrLicense;
  const license = (await db.filter({ license_key: key }))[0];
  if (!license) return refuse(404, "invalid_key", "That license key doesn't exist.");
  if (license.revoked) return refuse(403, "revoked", "This license has been disabled. Contact OCR Audio support.");
  if (license.machine_id && license.machine_id !== machine) return taken();

  if (!license.machine_id) {
    // The claim. Base44 checks a query for ONE id with plain values again at the moment it writes, so of all the computers that
    // got this far only one can win. Keep it that way: no $in or $or here, and no update() by id, which would let both through.
    const claim = await db.updateMany(
      { id: license.id, machine_id: license.machine_id ?? null },
      { $set: { machine_id: machine, machine_name: machineName, activated_at: new Date().toISOString() } });
    if (claim.updated !== 1) {
      const now = await db.get(license.id);
      if (now?.machine_id !== machine) return taken();      // it is ours when the same computer asked twice
    }
  }
  // Still ours, and still allowed? Counts the activation in the same step.
  const seen = await db.updateMany({ id: license.id, machine_id: machine, revoked: license.revoked ?? null }, { $set: { last_product: product }, $inc: { activations: 1 } });
  if (seen.updated !== 1) return taken();

  // product "*" = valid for every OCR Audio plugin on this computer
  const token = await signToken({ v: 2, product: "*", key, machine, email: license.email, name: license.name || "",
                                  issued: Math.floor(Date.now() / 1000) }, privateKey);
  return Response.json({ ok: true, token, licensed_to: license.name || license.email });
}
