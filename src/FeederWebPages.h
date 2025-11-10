#ifndef _FEEDERWEBPAGES_H_
#define _FEEDERWEBPAGES_H_

// Image sensor settings page
const char  FEEDER_SETUP_PAGE[] PROGMEM = R"*(
{
  "title": "Feeder",
  "uri": "/_feeder",
  "menu": true,
  "element": [
    {
      "name": "css",
      "type": "ACStyle",
      "value": ".noorder label{display:inline-block;min-width:150px;padding:5px;} .noorder select{width:160px} .magnify{width:20px}"
    },
    {
      "name": "int_enabled",
      "type": "ACSelect",
      "label": "Fixed intervals",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "int_inc",
      "type": "ACInput",
      "label": "Feeding interval (h)",
      "apply": "number"
    },
    {
      "name": "int_val",
      "type": "ACInput",
      "label": "Feeding time (s)",
      "apply": "number"
    },
    {
      "name": "int_next",
      "type": "ACText",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "runFeeder",
      "type": "ACSubmit",
      "value": "Run",
      "uri": "/runFeeder"
    },
    {
      "name": "nl01",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "m_enabled",
      "type": "ACSelect",
      "label": "Morning",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "m_inc",
      "type": "ACInput",
      "label": "hh:mm",
      "apply": "text"
    },
    {
      "name": "m_val",
      "type": "ACInput",
      "label": "Feeding time (s)",
      "apply": "number"
    },
    {
      "name": "m_next",
      "type": "ACText",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "n_enabled",
      "type": "ACSelect",
      "label": "Noon",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "n_inc",
      "type": "ACInput",
      "label": "hh:mm",
      "apply": "text"
    },
    {
      "name": "n_val",
      "type": "ACInput",
      "label": "Feeding time (s)",
      "apply": "number"
    },
    {
      "name": "n_next",
      "type": "ACText",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "e_enabled",
      "type": "ACSelect",
      "label": "Evening",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "e_inc",
      "type": "ACInput",
      "label": "hh:mm",
      "apply": "text"
    },
    {
      "name": "e_val",
      "type": "ACInput",
      "label": "Feeding time (s)",
      "apply": "number"
    },
    {
      "name": "e_next",
      "type": "ACText",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "setDaily",
      "type": "ACSubmit",
      "value": "Reset",
      "uri": "/setDaily"
    },
    {
      "name": "setFeeder",
      "type": "ACSubmit",
      "value": "Set",
      "uri": "/setFeeder"
    },
    {
      "name": "nl02",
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

// Transition destination for FEEDER_SETUP_PAGE
// It will invoke the handler as setFeeder function.
// The `response` is an attribute added in AutoConnect v1.3.2 to suppress the
// HTTP response from AutoConnect. AutoConnectAux handlers with the
// `"response":false` can return their own HTTP response.
const char  FEEDER_SETUP_EXEC[] PROGMEM = R"*(
{
  "title": "Feeder",
  "uri": "/setFeeder",
  "response": false,
  "menu": false
}
)*";


#endif
