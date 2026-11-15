// the elements we want access to
const body = document.querySelector("body");
const rslider = document.querySelector("#rslider");
const gslider = document.querySelector("#gslider");
const bslider = document.querySelector("#bslider");
const button = document.querySelector("button");

let currentBackgroundColor = {
	red: 0,
	green: 0,
	blue: 0
}

document.querySelector("#main").style.backgroundColor = `rgb(${currentBackgroundColor.red}, ${currentBackgroundColor.green}, ${currentBackgroundColor.blue}`

// listeners for the sliders - each logs the value
// then calls the "setRGB()" function below
rslider.addEventListener("input", (event) => {
	console.log(event.target.value);
	setRGB({red: event.target.value});
});

gslider.addEventListener("input", (event) => {
	console.log(event.target.value);
	setRGB({green: event.target.value});
});

bslider.addEventListener("input", (event) => {
	console.log(event.target.value);
	setRGB({blue: event.target.value});
});


// listener for the button - calls the "randomRGB()"
// function below
button.addEventListener("click", () => {
	randomRGB();
});

// how do you make this work?
function setRGB({red, green, blue}) {
	console.log("setRGB Function");
	if (red) {
		currentBackgroundColor.red = red;
	} else if (green) {
		currentBackgroundColor.green = green;
	} else {
		currentBackgroundColor.blue = blue;
	}
	body.style.backgroundColor = `rgb(${currentBackgroundColor.red}, ${currentBackgroundColor.green}, ${currentBackgroundColor.blue})`;
	console.log(`set RGB ${currentBackgroundColor.toString()}`);
};

// how do you make this work?
function randomRGB() {
	console.log("randomRGB Function");
	const r = Math.floor((Math.random() * 255))
	const g = Math.floor((Math.random() * 255))
	const b = Math.floor((Math.random() * 255))
	currentBackgroundColor = {red: r, green: g, blue: b}
	body.style.backgroundColor = `rgb(${currentBackgroundColor.red}, ${currentBackgroundColor.green}, ${currentBackgroundColor.blue})`
	rslider.value = r;
	gslider.value = g;
	bslider.value = b;
	console.log(`set RGB ${currentBackgroundColor.toString()}`);
}
