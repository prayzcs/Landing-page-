// ==========================================================================
// DJ NAME — Booking Landing Page
// ==========================================================================

// Setze hier deine eigene Formspree-Endpoint-URL ein.
// Registrierung (kostenlos): https://formspree.io
// Nach dem Anlegen eines Formulars bekommst du eine URL wie:
// "https://formspree.io/f/xxxxxxx" — hier eintragen:
const FORMSPREE_ENDPOINT = "https://formspree.io/f/YOUR_FORM_ID";

document.addEventListener("DOMContentLoaded", () => {
  initNav();
  initRevealAnimations();
  initStatsCounter();
  initToTopButton();
  initBookingForm();
  document.getElementById("year").textContent = new Date().getFullYear();
});

// ---------------------------------------------------------------------
// Navigation: sticky background + mobile toggle + active link highlight
// ---------------------------------------------------------------------
function initNav() {
  const nav = document.getElementById("nav");
  const toggle = document.getElementById("navToggle");
  const links = document.getElementById("navLinks");

  const onScroll = () => {
    nav.classList.toggle("scrolled", window.scrollY > 20);
  };
  onScroll();
  window.addEventListener("scroll", onScroll, { passive: true });

  toggle.addEventListener("click", () => {
    const isOpen = links.classList.toggle("open");
    toggle.setAttribute("aria-expanded", String(isOpen));
  });

  links.querySelectorAll("a").forEach((link) => {
    link.addEventListener("click", () => {
      links.classList.remove("open");
      toggle.setAttribute("aria-expanded", "false");
    });
  });
}

// ---------------------------------------------------------------------
// Reveal-on-scroll animations
// ---------------------------------------------------------------------
function initRevealAnimations() {
  const items = document.querySelectorAll(".reveal");
  if (!("IntersectionObserver" in window)) {
    items.forEach((el) => el.classList.add("in-view"));
    return;
  }
  const observer = new IntersectionObserver(
    (entries) => {
      entries.forEach((entry) => {
        if (entry.isIntersecting) {
          entry.target.classList.add("in-view");
          observer.unobserve(entry.target);
        }
      });
    },
    { threshold: 0.15 }
  );
  items.forEach((el) => observer.observe(el));
}

// ---------------------------------------------------------------------
// Animated stat counters
// ---------------------------------------------------------------------
function initStatsCounter() {
  const stats = document.querySelectorAll(".stat-num");
  if (!stats.length) return;

  const animateCount = (el) => {
    const target = parseInt(el.dataset.count, 10) || 0;
    const duration = 1400;
    const start = performance.now();

    const tick = (now) => {
      const progress = Math.min((now - start) / duration, 1);
      const eased = 1 - Math.pow(1 - progress, 3);
      el.textContent = Math.round(eased * target);
      if (progress < 1) requestAnimationFrame(tick);
    };
    requestAnimationFrame(tick);
  };

  if (!("IntersectionObserver" in window)) {
    stats.forEach(animateCount);
    return;
  }
  const observer = new IntersectionObserver(
    (entries) => {
      entries.forEach((entry) => {
        if (entry.isIntersecting) {
          animateCount(entry.target);
          observer.unobserve(entry.target);
        }
      });
    },
    { threshold: 0.5 }
  );
  stats.forEach((el) => observer.observe(el));
}

// ---------------------------------------------------------------------
// Back-to-top button
// ---------------------------------------------------------------------
function initToTopButton() {
  const btn = document.getElementById("toTop");
  window.addEventListener(
    "scroll",
    () => btn.classList.toggle("visible", window.scrollY > 600),
    { passive: true }
  );
  btn.addEventListener("click", () => {
    window.scrollTo({ top: 0, behavior: "smooth" });
  });
}

// ---------------------------------------------------------------------
// Booking form: client-side validation + Formspree submission
// ---------------------------------------------------------------------
function initBookingForm() {
  const form = document.getElementById("bookingForm");
  const status = document.getElementById("formStatus");
  const submitBtn = document.getElementById("submitBtn");
  if (!form) return;

  const validators = {
    name: (v) => v.trim().length >= 2 || "Bitte gib deinen Namen ein.",
    email: (v) => /^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(v) || "Bitte gib eine gültige E-Mail-Adresse ein.",
    eventType: (v) => v !== "" || "Bitte wähle eine Event-Art.",
    eventDate: (v) => v !== "" || "Bitte wähle ein Datum.",
    venue: (v) => v.trim().length >= 2 || "Bitte gib eine Location oder Stadt an.",
    message: (v) => v.trim().length >= 10 || "Bitte beschreibe dein Event etwas genauer (min. 10 Zeichen).",
    consent: (checked) => checked || "Bitte bestätige die Zustimmung.",
  };

  const setFieldError = (field, msg) => {
    const wrapper = field.closest(".form-field");
    if (!wrapper) return;
    wrapper.classList.toggle("field-error", Boolean(msg));
    const errorEl = wrapper.querySelector(".error-msg");
    if (errorEl) errorEl.textContent = msg && typeof msg === "string" ? msg : "";
  };

  const validateField = (field) => {
    const rule = validators[field.name];
    if (!rule) return true;
    const value = field.type === "checkbox" ? field.checked : field.value;
    const result = rule(value);
    setFieldError(field, result === true ? "" : result);
    return result === true;
  };

  Object.keys(validators).forEach((name) => {
    const field = form.elements[name];
    if (!field) return;
    field.addEventListener("blur", () => validateField(field));
    field.addEventListener("input", () => {
      if (field.closest(".form-field")?.classList.contains("field-error")) {
        validateField(field);
      }
    });
  });

  form.addEventListener("submit", async (e) => {
    e.preventDefault();

    // Honeypot check — falls befüllt, still abbrechen (Bot)
    if (form.elements["_gotcha"].value) return;

    let isValid = true;
    Object.keys(validators).forEach((name) => {
      const field = form.elements[name];
      if (field && !validateField(field)) isValid = false;
    });

    if (!isValid) {
      status.textContent = "Bitte überprüfe die markierten Felder.";
      status.className = "form-status error";
      return;
    }

    if (FORMSPREE_ENDPOINT.includes("YOUR_FORM_ID")) {
      status.textContent =
        "Formular ist noch nicht eingerichtet: bitte FORMSPREE_ENDPOINT in script.js setzen.";
      status.className = "form-status error";
      return;
    }

    form.classList.add("submitting");
    submitBtn.disabled = true;
    status.textContent = "";
    status.className = "form-status";

    try {
      const response = await fetch(FORMSPREE_ENDPOINT, {
        method: "POST",
        headers: { Accept: "application/json" },
        body: new FormData(form),
      });

      if (response.ok) {
        status.textContent = "Danke! Deine Booking-Anfrage wurde gesendet. Ich melde mich zeitnah bei dir.";
        status.className = "form-status success";
        form.reset();
      } else {
        const data = await response.json().catch(() => null);
        const message =
          data?.errors?.map((err) => err.message).join(", ") ||
          "Etwas ist schiefgelaufen. Bitte versuche es später erneut oder schreib mir direkt per E-Mail.";
        status.textContent = message;
        status.className = "form-status error";
      }
    } catch (err) {
      status.textContent =
        "Netzwerkfehler. Bitte überprüfe deine Verbindung oder schreib mir direkt per E-Mail.";
      status.className = "form-status error";
    } finally {
      form.classList.remove("submitting");
      submitBtn.disabled = false;
    }
  });
}
