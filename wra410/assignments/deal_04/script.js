const settingsButton = document.getElementById("settings-button");
const settingsContent = document.getElementById("settings-content");
const settingsButtonLabelMap = {
  default: ["SETTINGS >", "SETTINGS v"],
  minified: [">", "v"],
};
let settingsButtonLabel = settingsButtonLabelMap.default;

let settingsOpen = false;

class Setting {
  constructor(id, label, parent) {
    this.id = id;
    this.label = label;
    this.parent = parent;
  }
  renderElement() {
    throw new Error("renderElement() must be implemented");
  }
}
class BooleanSetting extends Setting {
  constructor(id, label, parent, val, callback = null) {
    super(id, label, parent);
    this.val = val;
    this.callback = callback;
  }
  init() {
    const localVal = localStorage.getItem(this.id);
    if (localVal !== null) {
      this.val = localVal === "true";
    }
    this.callback?.(this.val);
  }
  renderElement() {
    const labelNode = document.createElement("label");
    labelNode.htmlFor = this.id;
    labelNode.classList.add("bool-label-container");

    const labelTextNode = document.createElement("span");
    labelTextNode.innerText = this.label;

    const checkboxNode = document.createElement("input");
    checkboxNode.type = "checkbox";
    checkboxNode.name = this.id;
    checkboxNode.id = this.id;
    checkboxNode.checked = this.val;

    const checkmarkNode = document.createElement("span");
    checkmarkNode.classList.add("checkmark");

    labelNode.appendChild(checkboxNode);
    labelNode.appendChild(checkmarkNode);
    labelNode.appendChild(labelTextNode);
    const parentContainer =
      this.parent instanceof PageSetting ? this.parent.container : this.parent;

    parentContainer.appendChild(labelNode);
    checkboxNode.addEventListener("change", () => {
      this.setValue(checkboxNode.checked);
    });
  }
  setValue(val) {
    this.val = val;
    localStorage.setItem(this.id, val);
    this.callback?.(val);
  }
}

class RadioSetting extends BooleanSetting {
  constructor(id, label, parent, val, group, callback = null) {
    super(id, label, parent, val, callback);
    this.group = group;
  }

  init() {
    const localSelection = localStorage.getItem(this.group);

    if (localSelection !== null) {
      this.val = localSelection === this.id;
      if (this.val) {
        this.callback?.(true);
      }
    }
  }

  renderElement() {
    const labelNode = document.createElement("label");
    labelNode.htmlFor = this.id;
    labelNode.classList.add("bool-label-container");

    const labelTextNode = document.createElement("span");
    labelTextNode.innerText = this.label;

    const radioNode = document.createElement("input");
    radioNode.type = "radio";
    radioNode.name = this.group;
    radioNode.id = this.id;
    radioNode.checked = this.val;

    const checkmarkNode = document.createElement("span");
    checkmarkNode.classList.add("checkmark");

    labelNode.appendChild(radioNode);
    labelNode.appendChild(checkmarkNode);
    labelNode.appendChild(labelTextNode);

    const parentContainer =
      this.parent instanceof PageSetting ? this.parent.container : this.parent;

    parentContainer.appendChild(labelNode);

    radioNode.addEventListener("change", () => {
      if (radioNode.checked) {
        this.setValue(true);
      }
    });
  }

  setValue(val) {
    if (!val) return;

    this.val = true;
    localStorage.setItem(this.group, this.id);
    this.callback?.(true);
  }
}

class PageSetting extends Setting {
  constructor(id, label, parent, options = [], callback = null) {
    super(id, label, parent);
    this.options = options;
    this.container = settingsContent;
    this.element = null;
    this.callback = callback;
  }

  init() {
    for (const option of this.options) {
      option.init?.();
    }
  }

  addOption(option) {
    this.options.push(option);
  }

  getParentContainer() {
    return this.parent instanceof PageSetting
      ? this.parent.container
      : this.parent;
  }

  renderElement() {
    const node = document.createElement("div");
    const labelNode = document.createElement("span");

    labelNode.innerHTML = this.label;
    node.appendChild(labelNode);

    this.element = node;
    this.getParentContainer().appendChild(node);

    node.addEventListener("click", () => {
      this.renderPage();
    });
  }

  renderPage() {
    this.callback?.();

    console.log(`render page ${this.id} triggered`);

    this.container.innerHTML = "";

    if (this.parent instanceof PageSetting) {
      const backButtonNode = document.createElement("div");
      backButtonNode.innerHTML = "< BACK";

      this.container.appendChild(backButtonNode);

      backButtonNode.addEventListener("click", () => {
        this.parent.renderPage();
      });
    }

    for (const i of this.options) {
      i.renderElement();
    }
  }
}

const mainPage = new PageSetting("main", "main", settingsContent);

mainPage.addOption(
  new BooleanSetting(
    "minifySettings",
    "Minify Settings",
    mainPage,
    false,
    minifySettings,
  ),
);

mainPage.addOption(
  new BooleanSetting(
    "shadersEnabled",
    "Shaders Enabled",
    mainPage,
    true,
    toggleShaders,
  ),
);

const shaderSelection = new PageSetting(
  "shaderSelection",
  "Shader Selection >",
  mainPage,
  [],
);

mainPage.addOption(shaderSelection);

function getShaders() {
  const shaderList = UTF8ToString(Module._get_shader_list()).split(",");
  // it would definitely make more sense to get just the filename via C
  // for consistency purpose, but to be honest, I don't have it in me
  // right now.
  const currentShader = UTF8ToString(Module._get_current_shader()).split(
    "./shaders/",
  )[1];
  console.log(shaderList);
  shaderSelection.options = [];
  for (const i of shaderList) {
    const shaderSetting = new RadioSetting(
      i.split(".")[0],
      i,
      shaderSelection,
      i === currentShader,
      "shader",
      (checked) => {
        if (checked) {
          setShader(i);
        }
      },
    );

    shaderSelection.addOption(shaderSetting);
    shaderSetting.init();
  }
}

function setShader(shader) {
  Module.ccall("swap_shader", null, ["string"], [`./shaders/${shader}`]);

  for (const setting of shaderSelection.options) {
    setting.val = setting.id === shader.split(".")[0];
  }

  localStorage.setItem("shader", shader.split(".")[0]);

  shaderSelection.renderPage();
}

function minifySettings(bool) {
  settingsButtonLabel = bool
    ? settingsButtonLabelMap.minified
    : settingsButtonLabelMap.default;
  settingsButton.innerHTML = settingsOpen
    ? settingsButtonLabel[1]
    : settingsButtonLabel[0];
}

function toggleShaders(bool) {
  Module.ccall("toggle_shader", null, ["boolean"], [bool]);
}

function toggleSettings() {
  if (!settingsOpen) {
    settingsOpen = true;
    settingsButton.innerHTML = settingsButtonLabel[1];
    settingsContent.classList.remove("hidden");
    mainPage.renderPage();
  } else {
    settingsOpen = false;
    settingsButton.innerHTML = settingsButtonLabel[0];
    settingsContent.classList.add("hidden");
    settingsContent.innerHTML = "";
  }
}

settingsButton.addEventListener("click", () => {
  toggleSettings();
});

let preloaderInterval;
const preloaderWrapper = document.getElementById("preloader-wrapper");
const preloader = document.getElementById("preloader");

function preloaderLoop() {
  const preloaderText = ["Loading .", "Loading ..", "Loading ...", "Loading"];
  let index = 0;

  preloaderInterval = setInterval(() => {
    preloader.innerText = preloaderText[index];
    index = (index + 1) % preloaderText.length;
  }, 500);
}

preloaderLoop();

Module.onRuntimeInitialized = async () => {
  await Promise.all([new Promise((resolve) => setTimeout(resolve, 1800))]);
  clearInterval(preloaderInterval);
  preloaderWrapper.classList.add("hidden");
  mainPage.init();
  getShaders();
};
