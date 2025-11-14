#ifndef _AUXWEBPAGES_H_
#define _AUXWEBPAGES_H_

// Image sensor settings page
const char  AUX_SETUP_PAGE[] PROGMEM = R"*(
{
  "title": "Aux",
  "uri": "/_aux",
  "menu": true,
  "element": [
    {
      "name": "css",
      "type": "ACStyle",
      "value": ".noorder label{display:inline-block;min-width:150px;padding:5px;} .noorder select{width:160px} .magnify{width:20px}"
    },
    {
      "name": "dht_enabled",
      "type": "ACSelect",
      "label": "DHT",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "dht_int",
      "type": "ACInput",
      "label": "DHT interval (s)",
      "apply": "number"
    },
    {
      "name": "led_enabled",
      "type": "ACSelect",
      "label": "Led",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "led_blink",
      "type": "ACSelect",
      "label": "Blink",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "led_on",
      "type": "ACInput",
      "label": "Led on (s)",
      "apply": "text"
    },
    {
      "name": "led_off",
      "type": "ACInput",
      "label": "Led off (s)",
      "apply": "number"
    },
    {
      "name": "led_off_s",
      "type": "ACInput",
      "label": "Led off short (s)",
      "apply": "number"
    },
    {
      "name": "nl01",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "cpr_timeout",
      "type": "ACInput",
      "label": "CP timeout (m)",
      "apply": "number"
    },
    {
      "name": "setAux",
      "type": "ACSubmit",
      "value": "Set",
      "uri": "/setAux"
    },
    {
      "name": "nl02",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "formatFS",
      "type": "ACSubmit",
      "value": "Format FS",
      "uri": "/formatFS"
    },
    {
      "name": "nl03",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "dht",
      "type": "ACText",
      "value": "H: 0%; T: 0° C",
      "style": "text-align:center;"
    },
    {
      "name": "js",
      "type": "ACElement",
      "value": "<script type='text/javascript'>var xhr;function clock(){xhr.open('GET', '/dht');xhr.responseType='text';xhr.send();}window.onclose=function(){xhr.abort();};window.onload=function(){xhr=new XMLHttpRequest();xhr.onreadystatechange=function(){if(this.readyState==4&&xhr.status==200){document.getElementById('dht').innerHTML=this.responseText;}};setInterval(clock,1000);};</script>"
    }
  ]
}
)*";

// Transition destination for AUX_SETUP_PAGE
// It will invoke the handler as setFeeder function.
// The `response` is an attribute added in AutoConnect v1.3.2 to suppress the
// HTTP response from AutoConnect. AutoConnectAux handlers with the
// `"response":false` can return their own HTTP response.
const char  AUX_SETUP_EXEC[] PROGMEM = R"*(
{
  "title": "Aux",
  "uri": "/setAux",
  "response": false,
  "menu": false
}
)*";

const char  AUX_FORMAT_EXEC[] PROGMEM = R"*(
{
  "title": "Aux",
  "uri": "/formatFS",
  "response": false,
  "menu": false
}
)*";

#endif
