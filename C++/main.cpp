// main.cpp
#include <drogon/drogon.h>
#include <drogon/HttpAppFramework.h>
#include <drogon/HttpController.h>
#include <nlohmann/json.hpp>
#include <qrencode.h> // libqrencode
#include <uuid/uuid.h>

using namespace drogon;
using json = nlohmann::json;

// Simple middleware to attach tenant_slug into HttpRequest attributes
class TenantMiddleware : public HttpFilter<TenantMiddleware>
{
public:
    virtual void doFilter(const HttpRequestPtr &req, FilterCallback &&fcb) override
    {
        // Resolution: first try header X-Tenant-Slug, else path param 't'
        std::string tenantSlug;
        if (req->getHeader("X-Tenant-Slug").size())
        {
            tenantSlug = req->getHeader("X-Tenant-Slug");
        }
        else
        {
            // try path /t/{tenant}/...
            auto path = req->getPath();
            // naive parsing
            auto pos = path.find("/t/");
            if (pos != std::string::npos)
            {
                auto start = pos + 3;
                auto end = path.find('/', start);
                tenantSlug = path.substr(start, end - start);
            }
        }
        if (tenantSlug.empty())
        {
            // fallback: 400
            auto resp = HttpResponse::newHttpResponse();
            resp->setStatusCode(k400BadRequest);
            resp->setBody("Missing tenant slug");
            req->setAttribute("tenant_slug", std::string("")); // still set
            fcb(resp);
            return;
        }
        req->setAttribute("tenant_slug", tenantSlug);
        fcb();
    }
};

// helper: generate QR PNG bytes from URL using libqrencode
std::vector<unsigned char> generateQR(const std::string &text, int size = 256)
{
    QRcode *qrcode = QRcode_encodeString(text.c_str(), 0, QR_ECLEVEL_L, QR_MODE_8, 1);
    if (!qrcode)
        return {};
    int qsize = qrcode->width;
    // create simple monochrome PNG using stb or write raw PBM for simplicity:
    // For brevity, return raw bitmap (1 byte per pixel). In production, use libpng.
    int scale = size / qsize;
    int outw = qsize * scale;
    std::vector<unsigned char> pixels(outw * outw);
    for (int y = 0; y < qsize; ++y)
    {
        for (int x = 0; x < qsize; ++x)
        {
            int v = qrcode->data[y * qsize + x] & 0x1;
            for (int dy = 0; dy < scale; ++dy)
                for (int dx = 0; dx < scale; ++dx)
                    pixels[(y * scale + dy) * outw + (x * scale + dx)] = v ? 0 : 255; // 0 black, 255 white
        }
    }
    QRcode_free(qrcode);
    // In real app: encode to PNG and return bytes. Here we return raw bitmap prefixed with width
    std::vector<unsigned char> out;
    out.push_back((unsigned char)(outw >> 8));
    out.push_back((unsigned char)(outw & 0xFF));
    out.insert(out.end(), pixels.begin(), pixels.end());
    return out;
}

// Controller: public menu
class MenuController : public drogon::HttpController<MenuController>
{
public:
    METHOD_LIST_BEGIN
    ADD_METHOD_TO(MenuController::getMenu, "/t/{2}/m/{1}", Get); // /t/{tenant}/m/{menu}
    ADD_METHOD_TO(MenuController::getQR, "/qr/{2}/{1}", Get);    // /qr/{tenant}/{menu}
    METHOD_LIST_END

    void getMenu(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback,
                 std::string menuSlug, std::string tenantSlug)
    {
        // TODO: query DB for menu by tenantSlug & menuSlug
        json menu;
        menu["title"] = "Mẫu menu - " + menuSlug;
        menu["items"] = json::array({{{"name", "Phở Bò"}, {"price", 45000}, {"desc", "Phở bò tái"}},
                                     {{"name", "Trà đá"}, {"price", 5000}, {"desc", "Trà đá mát"}}});
        auto resp = HttpResponse::newHttpJsonResponse(menu);
        callback(resp);
    }

    void getQR(const HttpRequestPtr &req, std::function<void(const HttpResponsePtr &)> &&callback,
               std::string menuSlug, std::string tenantSlug)
    {
        // generate URL customers will open
        std::string url = "https://menu.example.com/t/" + tenantSlug + "/m/" + menuSlug;
        auto img = generateQR(url, 512);
        if (img.empty())
        {
            callback(HttpResponse::newHttpResponse());
            return;
        }
        // For demo, return raw bytes as application/octet-stream
        auto resp = HttpResponse::newHttpResponse();
        resp->setContentTypeCode(CT_APPLICATION_OCTET_STREAM);
        resp->setBody(std::string(reinterpret_cast<char *>(img.data()), img.size()));
        callback(resp);
    }
};

int main()
{
    // Register middleware
    app().registerFilter<TenantMiddleware>();
    app().registerController(std::make_shared<MenuController>());
    app().addListener("0.0.0.0", 8080);
    app().run();
    return 0;
}
