#include "svg.hpp"
#include <iostream>
using namespace svg;
using namespace std;

struct EndInput {};
string ask(const string& label) {
    cout << label << ": ";
    string s;
    if (!getline(cin,s)) throw EndInput{};
    auto i=s.find_first_not_of(" \t\r");
    return i==string::npos ? "" : s.substr(i,s.find_last_not_of(" \t\r")-i+1);
}
template<class Check>
string checked(const string& label, Check valid) {
    while (true) {
        string s=ask(label);
        if (valid(s)) return s;
        cout<<"Ошибка. Проверьте формат и допустимые значения.\n";
    }
}
Numbers readValues(const string& label, size_t count, double low=-1e6, double high=1e6) {
    Numbers values;
    checked(label,[&](const string& s) {
        values.clear();
        istringstream in(s);
        string part;
        while (in>>part) {
            istringstream token(part);
            double x;
            if (!(token>>x) || !token.eof() || !isfinite(x) || x<low || x>high) return false;
            values.push_back(x);
        }
        return values.size()==count;
    });
    return values;
}
double scalar(const string& prompt,double lo=0,double hi=1e6) {
    return readValues(prompt+" ["+number(lo)+".."+number(hi)+"]",1,lo,hi)[0];
}
int integer(const string& prompt,int lo,int hi) {
    while (true) {
        double x=scalar(prompt,lo,hi);
        if (x==floor(x)) return int(x);
        cout<<"Нужно целое число.\n";
    }
}
bool oneOf(const string& s,const string& options) {
    return !s.empty() && s.find(' ')==string::npos &&
        (" "+options+" ").find(" "+s+" ")!=string::npos;
}
string choice(const string& label,const string& options) {
    return checked(label+" ("+options+")",[&](const string& s){ return oneOf(s,options); });
}
bool validColor(string s) {
    if (s.empty()) return false;
    if (s[0]=='#') return (s.size()==4 || s.size()==7) &&
        s.find_first_not_of("0123456789abcdefABCDEF",1)==string::npos;
    for (char& c:s) if (c>='A' && c<='Z') c+='a'-'A';
    if (s.substr(0,4)=="rgb(" && s.back()==')') {
        istringstream in(s.substr(4));
        for (int i=0;i<3;i++) {
            int n; char end;
            if (!(in>>n>>end) || n<0 || n>255 || end!=(i==2?')':',')) return false;
        }
        return in.peek()==EOF;
    }
    return oneOf(s,"aliceblue antiquewhite aqua aquamarine azure beige bisque black blanchedalmond "
        "blue blueviolet brown burlywood cadetblue chartreuse chocolate coral cornflowerblue cornsilk "
        "crimson cyan darkblue darkcyan darkgoldenrod darkgray darkgreen darkgrey darkkhaki darkmagenta "
        "darkolivegreen darkorange darkorchid darkred darksalmon darkseagreen darkslateblue darkslategray "
        "darkslategrey darkturquoise darkviolet deeppink deepskyblue dimgray dimgrey dodgerblue firebrick "
        "floralwhite forestgreen fuchsia gainsboro ghostwhite gold goldenrod gray green greenyellow grey "
        "honeydew hotpink indianred indigo ivory khaki lavender lavenderblush lawngreen lemonchiffon "
        "lightblue lightcoral lightcyan lightgoldenrodyellow lightgray lightgreen lightgrey lightpink "
        "lightsalmon lightseagreen lightskyblue lightslategray lightslategrey lightsteelblue lightyellow "
        "lime limegreen linen magenta maroon mediumaquamarine mediumblue mediumorchid mediumpurple "
        "mediumseagreen mediumslateblue mediumspringgreen mediumturquoise mediumvioletred midnightblue "
        "mintcream mistyrose moccasin navajowhite navy oldlace olive olivedrab orange orangered orchid "
        "palegoldenrod palegreen paleturquoise palevioletred papayawhip peachpuff peru pink plum powderblue "
        "purple red rosybrown royalblue saddlebrown salmon sandybrown seagreen seashell sienna silver "
        "skyblue slateblue slategray slategrey snow springgreen steelblue tan teal thistle tomato turquoise "
        "violet wheat white whitesmoke yellow yellowgreen transparent");
}
string color(string label,bool allowNone=true) {
    return checked(label+" (#RGB, #RRGGBB, rgb(r,g,b), имя)",[=](const string& s){
        return (allowNone && s=="none") || validColor(s);
    });
}
void style(SVGElement& e) {
    e.stroke=color("Контур");
    e.fill=color("Заливка");
    e.stroke_width=number(scalar("Толщина"));
}
void rectangle(SVGDocumentBuilder& b) {
    Numbers box;
    do {
        box=readValues("viewBox (minX minY ширина>0 высота>0)",4);
        if (box[2]<=0 || box[3]<=0) cout<<"Ошибка. Размеры viewBox должны быть положительными.\n";
    } while (box[2]<=0 || box[3]<=0);
    auto c=readValues("Центр cx cy",2);
    auto size=readValues("Ширина и высота (>0)",2,0.000001);
    double rx=scalar("rx",0,size[0]/2);
    double ry=scalar("ry",0,size[1]/2);
    auto r=make_unique<Rect>(c[0],c[1],size[0],size[1],rx,ry);
    double angle=scalar("Угол, градусы",-36000,36000);
    auto shift=readValues("Сдвиг dx dy",2);
    double k=scalar("Масштаб",0.001,1000);
    // Компенсируем перенос центра, вызванный масштабированием относительно начала.
    r->transform=op("translate",shift)+" "+op("rotate",{angle,c[0],c[1]})
        +" "+op("scale",{k})+" "+op("translate",{c[0]*(1/k-1),c[1]*(1/k-1)});
    style(*r);
    b.viewBox(box).add(move(r));
}
void nested(SVGDocumentBuilder& b,double w,double h) {
    int n=integer("Число уровней",2,100);
    double k=scalar("Множитель масштаба",0.01,1);
    auto step=readValues("Шаг dx dy",2);
    auto shift=readValues("Общий сдвиг dx dy",2);
    double angle=scalar("Общий угол",-36000,36000);
    double r=min(w,h)*0.34;
    unique_ptr<Group> inner;
    // Собираем дерево от внутренней группы к корню.
    for (int i=n-1;i>=0;--i) {
        auto g=make_unique<Group>();
        if (i==0) {
            g->transform=op("translate",{w/2+shift[0],h/2+shift[1]})+" "+op("rotate",{angle});
            g->stroke="white"; g->stroke_width="3";
        } else g->transform=op("translate",step)+" "+op("scale",{k});
        unique_ptr<SVGElement> e;
        if (i%2) e=make_unique<Circle>(0,0,r);
        else e=make_unique<Rect>(0,0,2*r,2*r,r/10,r/10);
        e->fill=vector<string>{"#15335A","#17A798","#FFBA58","#DB5156"}[i%4];
        e->transform=op("rotate",{i*6.0});
        g->add(move(e));
        if (inner) g->add(move(inner));
        inner=move(g);
    }
    b.add(move(inner));
}
void curve(SVGDocumentBuilder& b) {
    auto m=readValues("M x0 y0",2);
    auto c=readValues("C x1 y1 x2 y2 x3 y3",6);
    auto l=readValues("L x y",2);
    auto q=readValues("Q x1 y1 x2 y2",4);
    auto p=make_unique<Path>();
    p->moveTo(m[0],m[1]).cubicTo(c[0],c[1],c[2],c[3],c[4],c[5])
        .lineTo(l[0],l[1]).quadTo(q[0],q[1],q[2],q[3]);
    if (integer("Замкнуть (1 — да)",0,1)) p->closePath();
    p->dash=checked("Штрихи через пробел или none",[](const string& s){
        if (s=="none") return true;
        istringstream in(s);
        bool positive=false;
        string part;
        while (in>>part) {
            istringstream token(part);
            double x;
            if (!(token>>x) || !token.eof() || !isfinite(x) || x<0 || x>1e6) return false;
            positive |= x>0;
        }
        return positive;
    });
    p->cap=choice("Окончание","butt round square");
    p->join=choice("Стык","miter round bevel");
    style(*p);
    b.add(move(p));
}
void composition(SVGDocumentBuilder& b,double w,double h) {
    string id=checked("ID градиента",[](const string& s){
        string letters="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz_";
        return !s.empty() && letters.find(s[0])!=string::npos &&
            s.find_first_not_of(letters+"0123456789.-")==string::npos;
    });
    string dir=choice("Направление","horizontal vertical diagonal");
    LinearGradient grad{id,dir=="vertical"?"0%":"100%",dir=="horizontal"?"0%":"100%",{}};
    int n=integer("Число остановок",3,256);
    double offset=0;
    for (int i=1;i<=n;++i) {
        offset=scalar("Остановка "+to_string(i)+", offset",offset,1);
        string col=color("Цвет",false);
        grad.stops.push_back({offset,col,scalar("Непрозрачность",0,1)});
    }
    auto g=make_unique<Group>();
    while (true) {
        auto a=readValues("Матрица a b c d e f",6);
        if (abs(a[0]*a[3]-a[1]*a[2])>1e-12) {
            g->transform=op("matrix",a);
            break;
        }
        cout<<"Вырожденная матрица. Требуется |ad − bc| > 1e-12.\n";
    }
    double x=w/2,y=h/2,r=min(w,h)*0.41;
    Path petal;
    petal.moveTo(x,y+r*.18)
        .cubicTo(x-r*.9,y-r*.25,x-r*.38,y-r,x,y-r)
        .cubicTo(x+r*.38,y-r,x+r*.9,y-r*.25,x,y+r*.18).closePath();
    petal.fill="url(#"+id+")";
    petal.opacity="0.83";
    petal.stroke="white"; petal.stroke_width=number(r/90);
    for (int i=0;i<6;++i) {
        petal.transform=op("rotate",{60.0*i,x,y});
        g->add(petal.clone());
    }
    b.gradient(move(grad)).add(move(g));
}
int main() {
    try {
        while (true) {
            cout<<"\n=== Генератор SVG (C++17) ===\n"
                "1. Прямоугольник с преобразованиями\n"
                "2. Вложенные группы\n"
                "3. Контур Безье\n"
                "4. Вариант 1 — градиент и кривые Безье\n"
                "0. Выход\n";
            int task=integer("Пункт меню",0,4);
            if (!task) break;
            int w=integer("Ширина холста",1,100000);
            int h=integer("Высота холста",1,100000);
            SVGDocumentBuilder builder;
            builder.canvas(w,h);
            switch (task) {
                case 1: rectangle(builder); break;
                case 2: nested(builder,w,h); break;
                case 3: curve(builder); break;
                case 4: composition(builder,w,h); break;
            }
            auto doc=builder.build();
            while (true) {
                string file=checked("Имя файла (.svg)",[](const string& s){
                    return s.size()>4 && s.substr(s.size()-4)==".svg";
                });
                if (doc.save(file)) { cout<<"Сохранено: "<<file<<"\n"; break; }
                cout<<"Ошибка записи. Проверьте путь и права доступа.\n";
            }
        }
    } catch (const EndInput&) { return 0; }
}
