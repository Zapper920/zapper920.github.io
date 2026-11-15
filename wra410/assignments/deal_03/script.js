const monthSelector = document.getElementById("month");
const daySelector = document.getElementById("day");
const errorContainer = document.getElementById("error");
const contentContainer = document.getElementById("content");
const today = new Date();
var month = today.getMonth() + 1;
var day = today.getDate();
monthSelector.value = month;
daySelector.value = day;

async function getData(month, day) {
  const url = `https://api.wikimedia.org/feed/v1/wikipedia/en/onthisday/events/${month}/${day}`;
  const response = await fetch(url);
  if (!response.ok) {
    console.log("error");
    return;
  }
  const results = await response.json();
  contentContainer.innerHTML = results.events
    .map((i) => {
      const text = i.text;
      const year = i.year;
      const link = i.pages[0].content_urls.desktop.page;
      return `<div class="event" tabindex="0" onclick='window.location.href = "${link}"' onkeydown='if (event.key === "Enter") window.location.href = "${link}"'><p class="year">${year}</p><hr class="rule" /><p class="text">${text}</p></div>`;
    })
    .join("");
  const eventElements = document.querySelectorAll(".event");
  console.log(eventElements);
  eventElements.forEach((i) => {
    i.addEventListener("mouseover", () => {
      const hr = i.querySelector(".rule");
      hr.classList.add("w-100");
    });
    i.addEventListener("mouseout", () => {
      const hr = i.querySelector(".rule");
      hr.classList.remove("w-100");
    });
  });
  const preloader = document.getElementById("preloader-wrapper")
  preloader.style.opacity = 0;
  console.log(results);
}

function setInputFilter(textbox, inputFilter, errMsg) {
  [
    "input",
    "keydown",
    "keyup",
    "mousedown",
    "mouseup",
    "select",
    "contextmenu",
    "drop",
    "focusout",
  ].forEach(function (event) {
    textbox.addEventListener(event, function (e) {
      if (inputFilter(this.value)) {
        // Accepted value.
        if (["keydown", "mousedown", "focusout"].indexOf(e.type) >= 0) {
          this.classList.remove("input-error");
          this.setCustomValidity("");
        }

        this.oldValue = this.value;
        this.oldSelectionStart = this.selectionStart;
        this.oldSelectionEnd = this.selectionEnd;
      } else if (this.hasOwnProperty("oldValue")) {
        // Rejected value: restore the previous one.
        this.classList.add("input-error");
        this.setCustomValidity(errMsg);
        this.reportValidity();
        this.value = this.oldValue;
        this.setSelectionRange(this.oldSelectionStart, this.oldSelectionEnd);
      } else {
        // Rejected value: nothing to restore.
        this.value = "";
      }
    });
  });
}

setInputFilter(
  monthSelector,
  function (value) {
    return /^\d*$/.test(value);
  },
  "Only digits are allowed",
);

setInputFilter(
  daySelector,
  function (value) {
    return /^\d*$/.test(value);
  },
  "Only digits are allowed",
);

function toggleError(toggle, errorMsg = "") {
  if (toggle) {
    errorContainer.style.display = "block";
    errorContainer.innerHTML = errorMsg;
  } else {
    errorContainer.style.display = "none";
  }
}

monthSelector.addEventListener("keyup", (e) => {
  const daysInCurrentMonth = new Date(2000, Number(month), 0).getDate();
  if (e.target.value > 12 || e.target.value < 1) {
    toggleError(true, "Please input a month value between 1 and 12");
  } else if (daySelector.value > daysInCurrentMonth || daySelector.value < 1) {
    toggleError(
      true,
      `Please input a day value between 1 and ${daysInCurrentMonth}`,
    );
  } else {
    toggleError(false);
    month = e.target.value;
    getData(month, day);
  }
  console.log(
    `Days in current month: ${new Date(2000, Number(month), 0).getDate()}`,
  );
});

daySelector.addEventListener("keyup", (e) => {
  const daysInCurrentMonth = new Date(2000, Number(month), 0).getDate();
  if (e.target.value > daysInCurrentMonth || e.target.value < 1) {
    toggleError(
      true,
      `Please input a day value between 1 and ${daysInCurrentMonth}`,
    );
  } else {
    toggleError(false);
    day = e.target.value;
    getData(month, day);
  }
});

document.addEventListener("scroll", () => {
    var h = document.documentElement, 
    b = document.body,
    st = 'scrollTop',
    sh = 'scrollHeight';

    var percent = (h[st]||b[st]) / ((h[sh]||b[sh]) - h.clientHeight) * 100;
    document.getElementById("footer-scrollbar-filled").style.width = `${percent}%`
})





getData(month, day);
