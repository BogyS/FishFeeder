#ifndef _EMAILWEBPAGES_H_
#define _EMAILWEBPAGES_H_

// Image sensor settings page
const char  EMAIL_SETUP_PAGE[] PROGMEM = R"*(
{
  "title": "EMail",
  "uri": "/_email",
  "menu": true,
  "element": [
    {
      "name": "css",
      "type": "ACStyle",
      "value": ".noorder label{display:inline-block;min-width:150px;padding:5px;} .noorder select{width:160px} .magnify{width:20px}"
    },
    {
      "name": "enabled",
      "type": "ACSelect",
      "label": "E-Mail",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "host",
      "type": "ACInput",
      "label": "Host",
      "value": "",
      "apply": "text"
    },
    {
      "name": "port",
      "type": "ACInput",
      "label": "Port",
      "value": 0,
      "apply": "number"
    },
    {
      "name": "f_name",
      "type": "ACInput",
      "label": "From name",
      "value": "",
      "apply": "text"
    },
    {
      "name": "f_email",
      "type": "ACInput",
      "label": "From email",
      "value": "",
      "apply": "text"
    },
    {
      "name": "pw1",
      "type": "ACInput",
      "label": "Password",
      "value": "",
      "apply": "password"
    },
    {
      "name": "pw2",
      "type": "ACInput",
      "label": "Confirm password",
      "value": "",
      "apply": "password"
    },
    {
      "name": "t_name",
      "type": "ACInput",
      "label": "To name",
      "value": "",
      "apply": "text"
    },
    {
      "name": "t_email",
      "type": "ACInput",
      "label": "To email",
      "value": "",
      "apply": "text"
    },
    {
      "name": "subject",
      "type": "ACInput",
      "label": "Subject",
      "value": "",
      "apply": "text"
    },
    {
      "name": "nl01",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "sendlog_enabled",
      "type": "ACSelect",
      "label": "Send log",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 1
    },
    {
      "name": "sendlog_hm",
      "type": "ACInput",
      "label": "hh:mm",
      "apply": "text"
    },
    {
      "name": "sendlog_next",
      "type": "ACText",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "eraselog_enabled",
      "type": "ACSelect",
      "label": "Erase log",
      "option": [
        "Enabled",
        "Disabled"
      ],
      "selected": 2
    },
    {
      "name": "eraselog_d",
      "type": "ACInput",
      "label": "Days",
      "value": 1,
      "apply": "number"
    },
    {
      "name": "eraselog_hm",
      "type": "ACInput",
      "label": "hh:mm",
      "apply": "text"
    },
    {
      "name": "eraselog_next",
      "type": "ACText",
      "style": "text-align:center;color:#2f4f4f;",
      "posterior": "br"
    },
    {
      "name": "setLog",
      "type": "ACSubmit",
      "value": "Reset",
      "uri": "/setLog"
    },
    {
      "name": "nl02",
      "type": "ACText",
      "value": "<hr>"
    },
    {
      "name": "debug",
      "type": "ACInput",
      "label": "Debug",
      "value": 0,
      "apply": "number"
    },
    {
      "name": "max_try",
      "type": "ACInput",
      "label": "Max try",
      "value": 10,
      "apply": "number"
    },
    {
      "name": "setEMail",
      "type": "ACSubmit",
      "value": "Set",
      "uri": "/setEMail"
    },
    {
      "name": "nl03",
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

// Transition destination for EMAIL_SETUP_PAGE
// It will invoke the handler as setFeeder function.
// The `response` is an attribute added in AutoConnect v1.3.2 to suppress the
// HTTP response from AutoConnect. AutoConnectAux handlers with the
// `"response":false` can return their own HTTP response.
const char  EMAIL_SETUP_EXEC[] PROGMEM = R"*(
{
  "title": "EMail",
  "uri": "/setEMail",
  "response": false,
  "menu": false
}
)*";

#endif
