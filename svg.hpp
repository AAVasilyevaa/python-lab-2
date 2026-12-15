#pragma once
#include <memory>
#include <string>
#include <sstream>
#include <fstream>
#include <vector>
#include <cmath>
#include <algorithm>

namespace svg {
using namespace std;
using Numbers = vector<double>;

inline string number(double x, bool exact=false) {
    ostringstream out;
    out.precision(15);
    out << x;
    if (!exact) return out.str();
    double restored;
    if (istringstream(out.str()) >> restored && restored == x) return out.str();
    out.str("");
    out.precision(17);
    out << x;
    return out.str();
}
inline string list(const Numbers& values, bool exact=false) {
    string result;
    for (double x : values) {
        if (!result.empty()) result += " ";
        result += number(x,exact);
    }
    return result;
}
inline string attr(const string& key, const string& value) {
    if (value.empty()) return "";
    string escaped;
    for (char c : value) {
        if (c == '&') escaped += "&amp;";
        else if (c == '<') escaped += "&lt;";
        else if (c == '"') escaped += "&quot;";
        else escaped += c;
    }
    return " " + key + "=\"" + escaped + "\"";
}
inline string attr(const string& key, double x) { return attr(key, number(x)); }
inline string op(const string& name, const Numbers& args) {
    return name + "(" + list(args,name=="matrix") + ")";
}

struct SVGElement {
    string id, cssClass, fill, stroke, transform;
    string stroke_width, opacity;
    virtual ~SVGElement() = default;
    virtual string render(size_t indent = 0) const = 0;
    virtual unique_ptr<SVGElement> clone() const = 0;
protected:
    string start(size_t indent, const string& tag) const {
        return string(indent,' ') + "<" + tag + attr("id",id) + attr("class",cssClass)
            + attr("fill",fill) + attr("stroke",stroke) + attr("stroke-width",stroke_width)
            + attr("opacity",opacity) + attr("transform",transform);
    }
};


template<class T> struct Leaf : SVGElement {
    unique_ptr<SVGElement> clone() const override {
        return make_unique<T>(static_cast<const T&>(*this));
    }
};

struct Rect : Leaf<Rect> {
    double x,y,w,h,rx,ry;
    Rect(double cx,double cy,double width,double height,double a=0,double b=0)
        : x(cx-width/2),y(cy-height/2),w(width),h(height),rx(a),ry(b) {}
    string render(size_t i=0) const override {
        return start(i,"rect")+attr("x",x)+attr("y",y)+attr("width",w)+attr("height",h)
            +attr("rx",rx)+attr("ry",ry)+"/>\n";
    }
};
struct Circle : Leaf<Circle> {
    double x,y,r;
    Circle(double x,double y,double r): x(x),y(y),r(r) {}
    string render(size_t i=0) const override {
        return start(i,"circle")+attr("cx",x)+attr("cy",y)+attr("r",r)+"/>\n";
    }
};
struct Line : Leaf<Line> {
    double x1,y1,x2,y2;
    Line(double a,double b,double c,double d): x1(a),y1(b),x2(c),y2(d) {}
    string render(size_t i=0) const override {
        return start(i,"line")+attr("x1",x1)+attr("y1",y1)+attr("x2",x2)+attr("y2",y2)+"/>\n";
    }
};
struct Polyline : Leaf<Polyline> {
    Numbers points;
    explicit Polyline(Numbers p): points(move(p)) {
        if (points.size()<4 || points.size()%2) throw string("Нужны минимум две пары координат");
    }
    string render(size_t i=0) const override {
        return start(i,"polyline")+attr("points",list(points)) + "/>\n";
    }
};
class Path : public Leaf<Path> {
    string d;
    Path& command(string code, Numbers p) {
        for (double x : p) if (!isfinite(x)) throw string("Некорректная координата");
        if (!d.empty()) d += " ";
        d += code + " " + list(p);
        return *this;
    }
public:
    string dash,cap,join;
    Path& moveTo(double x,double y) { return command("M",{x,y}); }
    Path& lineTo(double x,double y) { return command("L",{x,y}); }
    Path& cubicTo(double a,double b,double c,double e,double x,double y) {
        return command("C",{a,b,c,e,x,y});
    }
    Path& quadTo(double a,double b,double x,double y) { return command("Q",{a,b,x,y}); }
    Path& closePath() { d+=" Z"; return *this; }
    string render(size_t i=0) const override {
        return start(i,"path")+attr("d",d)+attr("stroke-dasharray",dash)
            +attr("stroke-linecap",cap)+attr("stroke-linejoin",join)+"/>\n";
    }
};

using Elements = vector<unique_ptr<SVGElement>>;
struct Group : SVGElement {
    Elements children;
    void add(unique_ptr<SVGElement> child) { children.push_back(move(child)); }
    unique_ptr<SVGElement> clone() const override {
        auto g=make_unique<Group>();
        static_cast<SVGElement&>(*g)=*this;
        for (const auto& child : children) g->add(child->clone());
        return g;
    }
    string render(size_t i=0) const override {
        string s=start(i,"g")+">\n";
        for (const auto& child : children) s+=child->render(i+2);
        return s+string(i,' ')+"</g>\n";
    }
};

struct Stop { double offset; string color; double opacity; };
struct LinearGradient {
    string id, x2, y2;
    vector<Stop> stops;
    string render() const {
        string s="    <linearGradient"+attr("id",id)+attr("x1","0%")+attr("y1","0%")
            +attr("x2",x2)+attr("y2",y2)+">\n";
        for (const auto& p : stops)
            s+="      <stop"+attr("offset",p.offset)+attr("stop-color",p.color)
                +attr("stop-opacity",p.opacity)+"/>\n";
        return s+"    </linearGradient>\n";
    }
};

class SVGDocument {
    friend class SVGDocumentBuilder;
    double width=800,height=600;
    Numbers box{0,0,800,600};
    vector<LinearGradient> defs;
    Elements elements;
public:
    string render() const {
        string s="<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
            "<svg xmlns=\"http://www.w3.org/2000/svg\""+attr("width",width)
            +attr("height",height)+attr("viewBox",list(box))+">\n  <defs>\n";
        for (const auto& g : defs) s+=g.render();
        s+="  </defs>\n";
        for (const auto& e : elements) s+=e->render(2);
        return s+"</svg>\n";
    }
    bool save(const string& file) const {
        ofstream out(file);
        out << render();
        out.close();
        return !out.fail();
    }
};
class SVGDocumentBuilder {
    SVGDocument doc;
public:
    SVGDocumentBuilder& canvas(double w,double h) {
        doc.width=w; doc.height=h;
        return viewBox({0,0,w,h});
    }
    SVGDocumentBuilder& viewBox(Numbers box) { doc.box=move(box); return *this; }
    SVGDocumentBuilder& gradient(LinearGradient g) { doc.defs.push_back(move(g)); return *this; }
    SVGDocumentBuilder& add(unique_ptr<SVGElement> e) {
        doc.elements.push_back(move(e));
        return *this;
    }
    SVGDocument build() { return move(doc); }
};
}
