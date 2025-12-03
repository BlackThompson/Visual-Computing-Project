#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <cerrno>
#include <csignal>
#include <cstring>
#include <iostream>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "service/api.hpp"
#include "io/obj_export.hpp"

using sketch3d::Mesh3D;
using sketch3d::service::PipelineConfig;

namespace
{

constexpr int kDefaultPort = 5174;

void log(const std::string& msg)
{
    std::cout << "[service] " << msg << std::endl;
}

// Very small helper to URL-decode a subset of form-encoded strings.
std::string urlDecode(const std::string& s)
{
    std::string out;
    out.reserve(s.size());

    for (std::size_t i = 0; i < s.size(); ++i)
    {
        if (s[i] == '+')
        {
            out.push_back(' ');
        }
        else if (s[i] == '%' && i + 2 < s.size())
        {
            const char hi = s[i + 1];
            const char lo = s[i + 2];
            int value = 0;
            std::istringstream iss(std::string{hi, lo});
            iss >> std::hex >> value;
            out.push_back(static_cast<char>(value));
            i += 2;
        }
        else
        {
            out.push_back(s[i]);
        }
    }
    return out;
}

std::map<std::string, std::string> parseFormUrlEncoded(const std::string& body)
{
    std::map<std::string, std::string> result;

    std::size_t start = 0;
    while (start < body.size())
    {
        std::size_t amp = body.find('&', start);
        if (amp == std::string::npos)
            amp = body.size();

        std::size_t eq = body.find('=', start);
        if (eq != std::string::npos && eq < amp)
        {
            std::string key = body.substr(start, eq - start);
            std::string value = body.substr(eq + 1, amp - eq - 1);
            result[urlDecode(key)] = urlDecode(value);
        }

        start = amp + 1;
    }

    return result;
}

// Decode a base64 string (RFC 4648 basic alphabet). This is sufficient for
// decoding PNG data URLs sent from the React frontend.
std::vector<unsigned char> base64Decode(const std::string& input)
{
    static const std::string kAlphabet =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    std::vector<int> table(256, -1);
    for (std::size_t i = 0; i < kAlphabet.size(); ++i)
        table[static_cast<unsigned char>(kAlphabet[i])] = static_cast<int>(i);

    std::vector<unsigned char> out;
    out.reserve(input.size() * 3 / 4);

    int val = 0;
    int valBits = -8;

    for (unsigned char c : input)
    {
        if (table[c] == -1)
        {
            if (c == '=')
                break;
            continue; // Skip whitespace or unexpected characters.
        }
        val = (val << 6) + table[c];
        valBits += 6;
        if (valBits >= 0)
        {
            out.push_back(static_cast<unsigned char>((val >> valBits) & 0xFF));
            valBits -= 8;
        }
    }

    return out;
}

// Save a PNG image passed as a data URL (data:image/png;base64,...) or a bare
// base64 string to the given path on disk.
bool saveBase64PngToFile(const std::string& dataUrl, const std::string& path)
{
    // Strip data URL prefix if present.
    std::size_t comma = dataUrl.find(',');
    std::string base64Part =
        (comma != std::string::npos) ? dataUrl.substr(comma + 1) : dataUrl;

    std::vector<unsigned char> bytes = base64Decode(base64Part);
    if (bytes.empty())
    {
        log("Upload failed: decoded PNG bytes are empty");
        return false;
    }

    std::filesystem::create_directories(
        std::filesystem::path(path).parent_path());

    std::ofstream out(path, std::ios::binary);
    if (!out)
    {
        log("Upload failed: could not open output file " + path);
        return false;
    }

    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    if (!out.good())
    {
        log("Upload failed: write error for file " + path);
        return false;
    }

    log("Upload succeeded: wrote PNG to " + path);
    return true;
}

std::string readRequest(int clientFd)
{
    std::string data;
    char buffer[4096];

    // Read until we see the end of headers.
    while (data.find("\r\n\r\n") == std::string::npos)
    {
        ssize_t n = ::recv(clientFd, buffer, sizeof(buffer), 0);
        if (n <= 0)
            return {};
        data.append(buffer, static_cast<std::size_t>(n));
        if (data.size() > 1024 * 1024)
            break; // 1MB safety limit
    }

    // Find Content-Length to read the body (if any).
    std::size_t headerEnd = data.find("\r\n\r\n");
    if (headerEnd == std::string::npos)
        return data;

    std::string headers = data.substr(0, headerEnd);
    std::string body = data.substr(headerEnd + 4);

    std::size_t pos = headers.find("Content-Length:");
    std::size_t contentLength = 0;
    if (pos != std::string::npos)
    {
        pos += std::strlen("Content-Length:");
        while (pos < headers.size() && headers[pos] == ' ')
            ++pos;
        std::size_t end = headers.find("\r\n", pos);
        std::string lenStr = headers.substr(pos, end - pos);
        contentLength = static_cast<std::size_t>(std::strtoul(lenStr.c_str(), nullptr, 10));
    }

    while (body.size() < contentLength)
    {
        ssize_t n = ::recv(clientFd, buffer, sizeof(buffer), 0);
        if (n <= 0)
            break;
        body.append(buffer, static_cast<std::size_t>(n));
    }

    return headers + "\r\n\r\n" + body;
}

void sendHttpResponse(int clientFd, int statusCode, const std::string& statusText,
                      const std::string& body, const std::string& contentType)
{
    std::ostringstream oss;
    oss << "HTTP/1.1 " << statusCode << " " << statusText << "\r\n";
    oss << "Content-Type: " << contentType << "\r\n";
    oss << "Access-Control-Allow-Origin: *\r\n";
    oss << "Content-Length: " << body.size() << "\r\n";
    oss << "Connection: close\r\n\r\n";
    oss << body;

    const std::string response = oss.str();
    ::send(clientFd, response.data(), response.size(), 0);
}

bool parseRequestLine(const std::string& headers,
                      std::string& method,
                      std::string& path)
{
    std::size_t lineEnd = headers.find("\r\n");
    if (lineEnd == std::string::npos)
        return false;

    std::string firstLine = headers.substr(0, lineEnd);
    std::istringstream iss(firstLine);
    iss >> method >> path;
    return !method.empty() && !path.empty();
}

PipelineConfig buildConfigFromParams(const std::map<std::string, std::string>& params)
{
    PipelineConfig cfg;

    auto get = [&](const std::string& key, const std::string& def = "") -> std::string {
        auto it = params.find(key);
        if (it == params.end())
            return def;
        return it->second;
    };

    cfg.imagePath = get("image_path");
    cfg.experimentDir = get("experiment_dir", "experiments");

    // Contour config defaults (mirroring MainWindow ctor).
    cfg.contour.method = sketch3d::ContourMethod::Canny;
    cfg.contour.blurKernelSize = 5;
    cfg.contour.cannyThreshold1 = 50.0;
    cfg.contour.cannyThreshold2 = 150.0;
    cfg.contour.adaptiveBlockSize = 11;
    cfg.contour.adaptiveC = 2.0;

    const std::string contourMethod = get("contour_method", "canny");
    if (contourMethod == "otsu")
        cfg.contour.method = sketch3d::ContourMethod::OtsuThreshold;
    else if (contourMethod == "adaptive")
        cfg.contour.method = sketch3d::ContourMethod::AdaptiveThreshold;

    if (!get("blur").empty())
        cfg.contour.blurKernelSize = std::stoi(get("blur"));
    if (!get("canny_t1").empty())
        cfg.contour.cannyThreshold1 = std::stod(get("canny_t1"));
    if (!get("canny_t2").empty())
        cfg.contour.cannyThreshold2 = std::stod(get("canny_t2"));
    if (!get("adaptive_block").empty())
        cfg.contour.adaptiveBlockSize = std::stoi(get("adaptive_block"));
    if (!get("adaptive_c").empty())
        cfg.contour.adaptiveC = std::stod(get("adaptive_c"));

    // Simplification defaults.
    cfg.simplification.method = sketch3d::SimplificationMethod::DouglasPeucker;
    cfg.simplification.epsilon = 2.0f;
    cfg.simplification.targetPointCount = 64;

    const std::string simplMethod = get("simpl_method", "douglas");
    if (simplMethod == "none")
        cfg.simplification.method = sketch3d::SimplificationMethod::None;
    else if (simplMethod == "uniform")
        cfg.simplification.method = sketch3d::SimplificationMethod::UniformResample;

    if (!get("epsilon").empty())
        cfg.simplification.epsilon = std::stof(get("epsilon"));
    if (!get("target_points").empty())
        cfg.simplification.targetPointCount = std::stoi(get("target_points"));

    // Mesh config defaults.
    cfg.extrusion.height = 1.0f;
    cfg.extrusion.fillCaps = true;
    cfg.revolution.radialSegments = 64;
    cfg.revolution.closeSeam = true;
    cfg.revolution.fillCaps = true;
    cfg.useExtrusion = (get("mesh_method", "extrusion") != "revolution");

    if (!get("extrusion_height").empty())
        cfg.extrusion.height = std::stof(get("extrusion_height"));
    if (!get("revolve_segments").empty())
        cfg.revolution.radialSegments = std::stoi(get("revolve_segments"));
    if (!get("fill_caps").empty())
    {
        const std::string v = get("fill_caps");
        // Accept common truthy/falsey textual representations.
        const bool enabled =
            !(v == "0" || v == "false" || v == "False" || v == "FALSE");

        cfg.extrusion.fillCaps = enabled;
        cfg.revolution.fillCaps = enabled;
    }

    return cfg;
}

std::string meshToJson(const Mesh3D& mesh,
                       const sketch3d::MeshGenerationMetrics& metrics,
                       const sketch3d::SimplificationMetrics* simplMetrics)
{
    std::ostringstream oss;
    oss << "{";
    oss << "\"stats\":{";
    oss << "\"vertexCount\":" << metrics.stats.vertexCount << ",";
    oss << "\"triangleCount\":" << metrics.stats.triangleCount << ",";
    oss << "\"buildTimeMs\":" << metrics.buildTimeMs;
    oss << "},";

    if (simplMetrics)
    {
        oss << "\"simplification\":{";
        oss << "\"originalPointCount\":" << simplMetrics->originalPointCount << ",";
        oss << "\"simplifiedPointCount\":" << simplMetrics->simplifiedPointCount << ",";
        oss << "\"reductionRatio\":" << simplMetrics->reductionRatio << ",";
        oss << "\"meanSquaredError\":" << simplMetrics->meanSquaredError;
        oss << "},";
    }

    // Positions as flat array [x0,y0,z0,x1,y1,z1,...]
    oss << "\"positions\":[";
    for (std::size_t i = 0; i < mesh.positions.size(); ++i)
    {
        const auto& p = mesh.positions[i];
        oss << p.x << "," << p.y << "," << p.z;
        if (i + 1 < mesh.positions.size())
            oss << ",";
    }
    oss << "],";

    // Indices as flat array.
    oss << "\"indices\":[";
    for (std::size_t i = 0; i < mesh.indices.size(); ++i)
    {
        oss << mesh.indices[i];
        if (i + 1 < mesh.indices.size())
            oss << ",";
    }
    oss << "]";

    oss << "}";
    return oss.str();
}

void handleClient(int clientFd)
{
    std::string request = readRequest(clientFd);
    if (request.empty())
    {
        ::close(clientFd);
        return;
    }

    std::size_t headerEnd = request.find("\r\n\r\n");
    std::string headers = request.substr(0, headerEnd);
    std::string body = (headerEnd != std::string::npos)
                           ? request.substr(headerEnd + 4)
                           : std::string{};

    std::string method;
    std::string path;
    if (!parseRequestLine(headers, method, path))
    {
        sendHttpResponse(clientFd, 400, "Bad Request", "Invalid request line", "text/plain");
        ::close(clientFd);
        return;
    }

    if (method == "OPTIONS")
    {
        // Simple CORS preflight support.
        std::string resp =
            "HTTP/1.1 204 No Content\r\n"
            "Access-Control-Allow-Origin: *\r\n"
            "Access-Control-Allow-Methods: POST, OPTIONS\r\n"
            "Access-Control-Allow-Headers: Content-Type\r\n"
            "Content-Length: 0\r\n"
            "Connection: close\r\n\r\n";
        ::send(clientFd, resp.data(), resp.size(), 0);
        ::close(clientFd);
        return;
    }

    if (method != "POST")
    {
        sendHttpResponse(clientFd, 405, "Method Not Allowed", "Use POST", "text/plain");
        ::close(clientFd);
        return;
    }

    auto params = parseFormUrlEncoded(body);

    // Upload endpoint: accepts a base64-encoded PNG (typically a data URL)
    // and writes it to disk, returning the server-side path as JSON.
    if (path == "/api/sketch/upload")
    {
        auto it = params.find("image_base64");
        if (it == params.end())
        {
            sendHttpResponse(clientFd, 400, "Bad Request",
                             "Missing image_base64 parameter", "text/plain");
            ::close(clientFd);
            return;
        }

        const std::string source =
            (params.count("source") ? params["source"] : std::string("file"));
        const std::string filename =
            (params.count("filename")
                 ? params["filename"]
                 : (source == "canvas" ? "canvas.png" : "upload.png"));

        const std::string outPath = "uploads/" + filename;
        const bool ok = saveBase64PngToFile(it->second, outPath);
        if (!ok)
        {
            sendHttpResponse(clientFd, 500, "Internal Server Error",
                             "Failed to decode or write PNG", "text/plain");
            ::close(clientFd);
            return;
        }

        std::ostringstream oss;
        oss << "{\"ok\":true,\"path\":\"" << outPath << "\"}";
        sendHttpResponse(clientFd, 200, "OK", oss.str(), "application/json");
        ::close(clientFd);
        return;
    }

    PipelineConfig cfg = buildConfigFromParams(params);

    if (cfg.imagePath.empty())
    {
        sendHttpResponse(clientFd, 400, "Bad Request",
                         "Missing image_path parameter", "text/plain");
        ::close(clientFd);
        return;
    }

    log("Handling " + path + " with image_path=" + cfg.imagePath);

    if (path == "/api/contours/extract")
    {
        std::vector<sketch3d::Contour2D> contours;
        auto metrics = sketch3d::service::runContourExtraction(cfg, contours);

        std::ostringstream oss;
        oss << "{";
        oss << "\"contourCount\":" << metrics.contourCount << ",";
        oss << "\"averageLength\":" << metrics.averageLength << ",";
        oss << "\"processingTimeMs\":" << metrics.processingTimeMs;
        oss << "}";
        sendHttpResponse(clientFd, 200, "OK", oss.str(), "application/json");
    }
    else if (path == "/api/mesh/generate")
    {
        std::vector<sketch3d::Contour2D> contours;
        auto contourMetrics = sketch3d::service::runContourExtraction(cfg, contours);
        (void)contourMetrics;

        auto simplMetrics = sketch3d::service::runSimplificationOnLongest(cfg, contours);
        Mesh3D mesh;
        auto meshMetrics = sketch3d::service::runMeshGeneration(cfg, contours, mesh);

        const std::string bodyJson = meshToJson(mesh, meshMetrics, &simplMetrics);
        sendHttpResponse(clientFd, 200, "OK", bodyJson, "application/json");
    }
    else if (path == "/api/mesh/export-obj")
    {
        // For export we regenerate the mesh and write it to disk.
        std::vector<sketch3d::Contour2D> contours;
        auto contourMetrics = sketch3d::service::runContourExtraction(cfg, contours);
        (void)contourMetrics;

        auto simplMetrics = sketch3d::service::runSimplificationOnLongest(cfg, contours);
        (void)simplMetrics;

        Mesh3D mesh;
        auto meshMetrics = sketch3d::service::runMeshGeneration(cfg, contours, mesh);
        (void)meshMetrics;

        const std::string objPath = params.count("obj_path")
                                        ? params["obj_path"]
                                        : std::string("mesh.obj");
        sketch3d::exportMeshToObj(mesh, objPath);

        sendHttpResponse(clientFd, 200, "OK",
                         "{\"ok\":true,\"path\":\"" + objPath + "\"}",
                         "application/json");
    }
    else if (path == "/api/experiments/1")
    {
        sketch3d::service::runExperiment1(cfg);
        sendHttpResponse(clientFd, 200, "OK",
                         "{\"ok\":true,\"experiment\":1}", "application/json");
    }
    else if (path == "/api/experiments/2")
    {
        sketch3d::service::runExperiment2(cfg);
        sendHttpResponse(clientFd, 200, "OK",
                         "{\"ok\":true,\"experiment\":2}", "application/json");
    }
    else if (path == "/api/experiments/3")
    {
        sketch3d::service::runExperiment3(cfg);
        sendHttpResponse(clientFd, 200, "OK",
                         "{\"ok\":true,\"experiment\":3}", "application/json");
    }
    else
    {
        sendHttpResponse(clientFd, 404, "Not Found", "Unknown endpoint", "text/plain");
    }

    ::close(clientFd);
}

int createServerSocket(int port)
{
    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
    {
        std::perror("socket");
        return -1;
    }

    int opt = 1;
    ::setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(static_cast<uint16_t>(port));
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // 127.0.0.1 only

    if (::bind(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0)
    {
        std::perror("bind");
        ::close(fd);
        return -1;
    }

    if (::listen(fd, 16) < 0)
    {
        std::perror("listen");
        ::close(fd);
        return -1;
    }

    return fd;
}

} // namespace

int main(int argc, char* argv[])
{
    int port = kDefaultPort;
    if (argc >= 2)
    {
        port = std::atoi(argv[1]);
        if (port <= 0)
            port = kDefaultPort;
    }

    std::signal(SIGPIPE, SIG_IGN);

    int serverFd = createServerSocket(port);
    if (serverFd < 0)
    {
        std::cerr << "Failed to start server on port " << port << "\n";
        return 1;
    }

    log("Listening on http://127.0.0.1:" + std::to_string(port));

    while (true)
    {
        sockaddr_in clientAddr{};
        socklen_t len = sizeof(clientAddr);
        int clientFd = ::accept(serverFd, reinterpret_cast<sockaddr*>(&clientAddr), &len);
        if (clientFd < 0)
        {
            if (errno == EINTR)
                continue;
            std::perror("accept");
            break;
        }

        handleClient(clientFd);
    }

    ::close(serverFd);
    return 0;
}


