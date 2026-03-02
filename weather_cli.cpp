#include <cstddef>
#include <curl/curl.h>
#include <iostream>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <string>

using json = nlohmann::json;

// API KEY FOR OPENWEATHERMAP
std::string getApiKey() {
    const char* key = std::getenv("OPENWEATHER_API_KEY");
    if (!key) {
        throw std::runtime_error(
            "API key not found.\n"
            "Set it using:\n"
            "export OPENWEATHER_API_KEY=your_key"
        );
    }
    return std::string(key);
}

// BASE URL FOR OPENWEATHERMAP
const std::string BASE_URL = "https://api.openweathermap.org/data/2.5/weather";

// Mapping of weather codes to weather icons
const std::unordered_map<std::string, std::string> WEATHER_ICONS = {
    {"01d", "☀️"},  {"02d", "⛅️"}, {"03d", "☁️"},  {"04d", "☁️"},  {"09d", "🌧"},
    {"10d", "🌦"}, {"11d", "⛈"},  {"13d", "🌨"}, {"50d", "🌫"}, {"01n", "🌙"},
    {"02n", "☁️"},  {"03n", "☁️"},  {"04n", "☁️"},  {"09n", "🌧"}, {"10n", "🌦"},
    {"11n", "⛈"},  {"13n", "🌨"}, {"50n", "🌫"}};

// curl callback
size_t write_callback(void *contents, size_t size, size_t nmemb,
                      std::string *output) {
  size_t totalSize = size * nmemb;
  output->append((char *)contents, totalSize);
  return totalSize;
}

// HTTP get
std::string httpGET(const std::string &url) {
  CURL *curl = curl_easy_init();
  std::string response;

  if (!curl)
    throw std::runtime_error("Failed to initialize CURL");

  curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
  curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);

  CURLcode res = curl_easy_perform(curl);

  if (res != CURLE_OK) {
    curl_easy_cleanup(curl);
    throw std::runtime_error("Request failed.");
  }

  curl_easy_cleanup(curl);
  return response;
}

// color output
std::string green(const std::string &text) {
  return "\033[32m" + text + "\033[0m";
}

std::string red(const std::string &text) {
  return "\033[31m" + text + "\033[0m";
}

// ASCII title
std::string banner(const std::string &city) {
  std::string line(city.length() + 6, '=');
  return line + "\n== " + city + " ==\n" + line + "\n";
}

// main function
int main(int argc, char *argv[]) {

  if (argc < 2) {
    std::cout << "Usage: weather <city>\n";
    return 1;
  }

  std::string city = argv[1];

  try {
   std::string apiKey = getApiKey();

std::string url = BASE_URL + "?q=" + city +
                  "&appid=" + apiKey +
                  "&units=metric";

    std::string response = httpGET(url);
    auto data = json::parse(response);

    if (data.contains("cod") && data["cod"] != 200) {
      std::cout << red("Error: Unable to retrieve weather information.\n");
      return 1;
    }

    double temperature = data["main"]["temp"];
    double feels_like = data["main"]["feels_like"];
    std::string description = data["weather"][0]["description"];
    std::string icon = data["weather"][0]["icon"];
    std::string cityName = data["name"];
    std::string country = data["sys"]["country"];

    std::string weather_icon = "";
    if (WEATHER_ICONS.count(icon)) {
      weather_icon = WEATHER_ICONS.at(icon);
    }

    std::string output;
    output += banner(cityName + ", " + country);
    output += weather_icon + " " + description + "\n";
    output += "Temperature: " + std::to_string(temperature) + "°C\n";
    output += "Feels like: " + std::to_string(feels_like) + "°C\n";

    std::cout << green(output);

  } catch (std::exception &e) {
    std::cout << red(std::string("Error: ") + e.what() + "\n");
    return 1;
  }

  return 0;
}
