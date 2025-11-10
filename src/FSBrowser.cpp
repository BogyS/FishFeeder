#include "FSBrowser.h"

// holds the current upload
File fsUploadFile;

// format bytes
String formatBytes(size_t bytes)
{
    if (bytes < 1024)
        return String(bytes) + "B";
    else if (bytes < (1024 * 1024))
        return String(bytes / 1024.0) + "KB";
    else if (bytes < (1024 * 1024 * 1024))
        return String(bytes / 1024.0 / 1024.0) + "MB";
    else
        return String(bytes / 1024.0 / 1024.0 / 1024.0) + "GB";
}

String getDataType(const String &path)
{
    String dataType = "text/plain";
    if (path.endsWith(".html"))
        dataType = "text/html";
    else if (path.endsWith(".htm"))
        dataType = "text/html";
    else if (path.endsWith(".css"))
        dataType = "text/css";
    else if (path.endsWith(".js"))
        dataType = "application/javascript";
    else if (path.endsWith(".png"))
        dataType = "image/png";
    else if (path.endsWith(".gif"))
        dataType = "image/gif";
    else if (path.endsWith(".jpg"))
        dataType = "image/jpeg";
    else if (path.endsWith(".ico"))
        dataType = "image/x-icon";
    else if (path.endsWith(".xml"))
        dataType = "text/xml";
    else if (path.endsWith(".pdf"))
        dataType = "application/pdf";
    else if (path.endsWith(".zip"))
        dataType = "application/zip";
    else if (path.endsWith(".gz"))
        dataType = "application/x-gzip";
    return dataType;
}

bool handleFileRead(WebServer &server, String path)
{
    Serial.print("File Read: ");
    Serial.println(path.c_str());
    String dataType;
    if (server.hasArg("download"))
        dataType = "application/octet-stream";
    else
        dataType = getDataType(path);
    String pathWithGz = path + ".gz";
    if (SPIFFS.exists(pathWithGz) || SPIFFS.exists(path))
    {
        if (SPIFFS.exists(pathWithGz))
            path += ".gz";
        File file = SPIFFS.open(path, "r");
        //size_t sent = server.streamFile(file, dataType);
        server.streamFile(file, dataType);
        file.close();
        return true;
    }
    return false;
}

void handleFileDelete(WebServer &server)
{
    if (server.args() == 0)
        return server.send(500, "text/plain", "BAD ARGS");
    String path = server.arg(0);
    Serial.print("File Delete: ");
    Serial.println(path.c_str());
    if (path == "/")
        return server.send(500, "text/plain", "BAD PATH");
    if (!SPIFFS.exists(path))
        return server.send(404, "text/plain", "FileNotFound");
    SPIFFS.remove(path);
    server.send(200, "text/plain", "");
    path = String();
}

void handleFileList(WebServer &server)
{
    if (!server.hasArg("dir"))
    {
        server.send(500, "text/plain", "BAD ARGS");
        return;
    }
    String path = server.arg("dir");
    if (path != "/" && !SPIFFS.exists((char *)path.c_str()))
    {
        server.send(500, "text/plain", "BAD PATH");
        return;
    }
    File dir = SPIFFS.open((char *)path.c_str());
    path = String();
    if (!dir.isDirectory())
    {
        dir.close();
        server.send(500, "text/plain", "NOT DIR");
        return;
    }
    dir.rewindDirectory();

    String output = "[";
    for (int cnt = 0; true; ++cnt)
    {
        File entry = dir.openNextFile();
        if (!entry)
            break;

        if (cnt > 0)
            output += ',';

        output += "{\"type\":\"";
        output += (entry.isDirectory()) ? "dir" : "file";
        output += "\",\"name\":\"";
        // Ignore '/' prefix
        //output += entry.name() + 1;
        output += entry.name();
        output += "\"";
        output += "}";
        entry.close();
    }
    output += "]";
    server.send(200, "text/json", output);
    dir.close();
}

void handleFileUpload(WebServer &server)
{
    if (server.uri() != "/edit")
        return;
    HTTPUpload &upload = server.upload();
    if (upload.status == UPLOAD_FILE_START)
    {
        String filename = upload.filename;
        if (!filename.startsWith("/"))
            filename = "/" + filename;
        Serial.print("File Upload: ");
        Serial.println(filename.c_str());
        fsUploadFile = SPIFFS.open(filename, "w");
        filename = String();
    }
    else if (upload.status == UPLOAD_FILE_WRITE)
    {
        if (fsUploadFile)
            fsUploadFile.write(upload.buf, upload.currentSize);
    }
    else if (upload.status == UPLOAD_FILE_END)
    {
        if (fsUploadFile)
            fsUploadFile.close();
        Serial.print("File Upload - size: ");
        String ts((unsigned long)upload.totalSize);
        Serial.println(ts.c_str());
    }
}

void handleFileCreate(WebServer &server)
{
    if (server.args() == 0)
        return server.send(500, "text/plain", "BAD ARGS");
    String path = server.arg(0);
    Serial.print("File Create: ");
    Serial.println(path.c_str());
    if (path == "/")
        return server.send(500, "text/plain", "BAD PATH");
    if (SPIFFS.exists(path))
        return server.send(500, "text/plain", "FILE EXISTS");
    File file = SPIFFS.open(path, "w");
    if (file)
        file.close();
    else
        return server.send(500, "text/plain", "CREATE FAILED");
    server.send(200, "text/plain", "");
    path = String();
}
