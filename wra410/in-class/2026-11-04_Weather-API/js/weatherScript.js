// the hourly forecast API for east lansing, MI
const url = 'https://api.weather.gov/gridpoints/GRR/82,39/forecast/hourly';

// right when the loads, run the function named 'weatherApp()'
weatherApp();

// the main weatherApp() function
async function weatherApp() {
	// call the getData() function to retrieve JSON from the URL above
	// and store it in the variable 'data'
	const data = await getData(url);
	// pass the returned data to the processData() function and store it
	// in a variable named "result"
	const result = processData(data);
	// print the result to the console
	
	console.log(data);
	document.getElementById("weather").innerHTML = result;
}

// this function takes the JSON data and formats it
function processData(dataArray) {
	// right now it does nothing at all, just returns it to the
	// whatever called it...
	// console.log(dataArray)
	const properties = dataArray.properties
	const periods = properties.periods
	for (let i = 0; i < periods.length; i++) {
		document.getElementById("weather").innerHTML = i;
	}
	var html = ["<h1>East Lansing Weather Report</h1>"];
	var lastDate = ""
	const currentTemp = periods[0].temperature
	const currentForecast = periods[0].shortForecast
	html.push(`<h2>Current Temperature: ${currentTemp}&#176;F</h2>`)
	html.push(`<h2>Current Forecast: <em>${currentForecast}</em></h2>`)
	const tableHeader = '<table><tr><td>Date</td><td></td><td></td><td>Temp</td><td>Forecast</td></tr>'
	html.push(tableHeader)
	periods.forEach((i) => {
		const options = { year: "numeric", month: "long" };
		const startTime = new Date(i.startTime)
		const endTime = new Date(i.endTime)
		const temp = `${i.temperature}`
		const forecast = `${i.shortForecast}`
		const color = `rgba(${(i.temperature / 100)*255}, 0, ${(1-(i.temperature / 100))*255})`
		const displayDate = new Date(i.startTime).getDate() == lastDate ? "" : `${String(startTime?.getMonth()).padStart(2, "0")}-${String(startTime?.getDate()).padStart(2, "0")}`
		html.push(`<tr><td class="display-date">${displayDate}</td><td class="display-time">${String(startTime?.getHours()).padStart(2, "0")}:${String(startTime?.getMinutes()).padStart(2, "0")} - ${String(endTime?.getHours()).padStart(2, "0")}:${String(endTime?.getMinutes()).padStart(2, "0")}</td><td> : </td><td class="display-temp" style="color: ${color}">${temp}&#176;F</td><td>${forecast}</td></tr>`)
		lastDate = new Date(i.startTime).getDate();
	})
	html.push("</table>")
	return html.join("");
}

// this is a helper function that retrieves the remote data,
// then passes it back as "live" JSON data to whatever called it
// you can ignore this, just know that the weatherApp() function calls it
async function getData(dataUrl) {
	const response = await fetch(dataUrl);
	if (!response.ok) {
		throw new Error(`An error has occured: ${response.status}`);
	}
	const json = await response.json();
	return json;
}
