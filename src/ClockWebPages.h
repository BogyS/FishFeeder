#ifndef _CLOCKWEBPAGES_H_
#define _CLOCKWEBPAGES_H_

// Image sensor settings page
const char  CLOCK_SETUP_PAGE[] PROGMEM = R"*(
{
  "title": "Clock",
  "uri": "/_clock",
  "menu": true,
  "element": [
    {
      "name": "css",
      "type": "ACStyle",
      "value": ".noorder label{display:inline-block;min-width:150px;padding:5px;} .noorder select{width:160px} .magnify{width:20px}"
    },
    {
      "name": "clks_enabled",
      "type": "ACSelect",
      "label": "Save time",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "clks_int",
      "type": "ACInput",
      "label": "Save time interval (h)",
      "apply": "number"
    },
    {
      "name": "txt",
      "type": "ACText",
      "value": "Applies after reboot or on update:",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "gmtOffset_sec",
      "type": "ACInput",
      "label": "GMT Offset (h)",
      "value": 0,
      "apply": "number"
    },
    {
      "name": "daylightOffset_sec",
      "type": "ACInput",
      "label": "Daylight Offset (h)",
      "value": 0,
      "apply": "number"
    },
    {
      "name": "set_date",
      "type": "ACInput",
      "label": "Date (yyyy-mm-dd):",
      "apply": "text"
    },
    {
      "name": "set_time",
      "type": "ACInput",
      "label": "Time (hh:mm.ss)",
      "apply": "text"
    },
    {
      "name": "setTime",
      "type": "ACSubmit",
      "value": "Set",
      "uri": "/setTime"
    },
    {
      "name": "updateTime",
      "type": "ACSubmit",
      "value": "Update",
      "uri": "/updateTime"
    },
    {
      "name": "nl01",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "time",
      "type": "ACText",
      "value": "00:00:00",
      "style": "text-align:center;"
    },
    {
      "name": "js",
      "type": "ACElement",
      "value": "<script type='text/javascript'>var xhr;function clock(){xhr.open('GET', '/clock');xhr.responseType='text';xhr.send();}window.onclose=function(){xhr.abort();};window.onload=function(){xhr=new XMLHttpRequest();xhr.onreadystatechange=function(){if(this.readyState==4&&xhr.status==200){document.getElementById('time').innerHTML=this.responseText;}};setInterval(clock,1000);};</script>"
    }
  ]
}
)*";

// Transition destination for CLOCK_SETUP_PAGE
// It will invoke the handler as setFeeder function.
// The `response` is an attribute added in AutoConnect v1.3.2 to suppress the
// HTTP response from AutoConnect. AutoConnectAux handlers with the
// `"response":false` can return their own HTTP response.
const char  CLOCK_SETUP_EXEC[] PROGMEM = R"*(
{
  "title": "Clock",
  "uri": "/setTime",
  "response": false,
  "menu": false
}
)*";

#endif
