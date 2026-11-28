// ===== توزيع الأجهزة الافتراضية على الـ Racks كمسألة CSP (CS 456، الواجب 4، الخيار B) =====
//
// كل جزء من المسألة له صنف (class) خاص به:
//   Variable   : متغير = جهاز افتراضي VM واحد
//   Domain     : الـ Racks التي ما زالت مسموحة لمتغير واحد
//   Assignment : الإسناد الحالي (أي Rack أُعطي لكل VM)
//   Constraint : الصنف الأب المجرد لكل القيود
//                  NotEqualConstraint, NotBothOnConstraint (قيود ثنائية)
//                  NotOnConstraint, OnlyOnConstraint       (قيود أحادية)
//   CSP        : المسألة كاملة (X, D, C)
//   Solver     : Backtracking العادي، و Backtracking + MRV + Forward Checking
//   ScenarioBuilder / Experiment : بناء التجارب الست وإجراء المقارنة
//
// لا توجد ثوابت عامة ولا دوال عامة. عدد الأجهزة وعدد الـ Racks لا يُكتبان في الكود
// كأرقام ثابتة، بل يُعطيان لكائن CSP عند إنشائه.

#include <iostream>                                   // للطباعة على الشاشة cout
#include <string>                                     // لاستعمال النصوص string
#include <vector>                                     // لاستعمال المصفوفات الديناميكية vector
#include <memory>                                     // للمؤشرات الذكية shared_ptr (بدل new و delete)
#include <chrono>                                     // لقياس زمن التنفيذ
using namespace std;                                  // حتى لا نكتب std:: قبل كل اسم

// ---------------------------------------------------------------- Variable
class Variable {                                      // صنف المتغير (جهاز افتراضي)
private:                                              // البيانات خاصة (Encapsulation)
    string name;                                      // اسم المتغير مثل VM1
public:                                               // الدوال العامة للصنف
    Variable(const string& n) : name(n) {}            // المُنشئ: يأخذ الاسم ويخزنه
    string getName() const { return name; }           // دالة تُرجع الاسم دون تعديله
};                                                    // نهاية صنف Variable

// ------------------------------------------------------------------ Domain
// القيم (الـ Racks) التي ما زالت مسموحة لمتغير واحد.
class Domain {                                        // صنف النطاق
private:                                              // بيانات خاصة
    vector<bool> allowed;                             // allowed[v] = هل القيمة v ما زالت مسموحة؟
public:                                               // دوال عامة
    Domain(int numValues) : allowed(numValues, true) {}   // المُنشئ: كل القيم مسموحة في البداية
    bool has(int value) const { return allowed[value]; }  // هل هذه القيمة ما زالت موجودة؟
    void remove(int value) { allowed[value] = false; }    // حذف قيمة من النطاق
    int size() const {                                // عدد القيم المتبقية (تستعمله MRV)
        int n = 0;                                    // عدّاد القيم المتبقية
        for (size_t v = 0; v < allowed.size(); v++)   // نمر على كل القيم
            if (allowed[v]) n++;                      // نعد القيمة إذا كانت مسموحة
        return n;                                     // نُرجع العدد
    }                                                 // نهاية دالة size
};                                                    // نهاية صنف Domain

// -------------------------------------------------------------- Assignment
// value[i] = رقم الـ Rack المعطى للجهاز i، أو -1 إذا لم يُسند بعد.
class Assignment {                                    // صنف الإسناد الحالي
private:                                              // بيانات خاصة
    vector<int> value;                                // قيمة كل متغير (-1 = غير مسند)
public:                                               // دوال عامة
    Assignment(int numVars) : value(numVars, -1) {}   // المُنشئ: كل المتغيرات غير مسندة
    void set(int var, int rack) { value[var] = rack; }    // إسناد Rack لجهاز
    void unset(int var) { value[var] = -1; }          // إلغاء الإسناد (للتراجع)
    int get(int var) const { return value[var]; }     // قراءة قيمة جهاز
    bool isAssigned(int var) const { return value[var] != -1; }   // هل أُسند هذا الجهاز؟
    bool isComplete() const {                         // هل أُسندت كل الأجهزة؟
        for (size_t i = 0; i < value.size(); i++)     // نمر على كل الأجهزة
            if (value[i] == -1) return false;         // وجدنا جهازًا غير مسند: الإسناد ناقص
        return true;                                  // كلها مسندة: الإسناد كامل
    }                                                 // نهاية دالة isComplete
};                                                    // نهاية صنف Assignment

// -------------------------------------------------------------- Constraint
// الصنف الأب المجرد: القيد يخص متغيرًا واحدًا (أحادي) أو متغيرين (ثنائي).
class Constraint {                                    // صنف القيد الأب
private:                                              // بيانات خاصة
    string name;                                      // اسم القيد
    int a, b;                                         // رقما الجهازين في القيد (b = -1 إذا كان أحاديًا)
protected:                                            // يراها الصنف نفسه والأبناء فقط
    int varA() const { return a; }                    // الجهاز الأول (للأبناء)
    int varB() const { return b; }                    // الجهاز الثاني (للأبناء)
    virtual bool holds(const Assignment& s) const = 0;   // قاعدة القيد: يعرّفها كل صنف ابن (= 0 يعني مجردة)
public:                                               // دوال عامة
    Constraint(const string& n, int x, int y = -1) : name(n), a(x), b(y) {}   // المُنشئ: الاسم والجهازان
    virtual ~Constraint() {}                          // هادم افتراضي حتى يُحذف الابن بشكل صحيح
    string getName() const { return name; }           // اسم القيد
    bool isBinary() const { return b != -1; }         // هل القيد ثنائي؟
    bool involves(int vm) const { return vm == a || vm == b; }   // هل القيد يخص هذا الجهاز؟
    int other(int vm) const { return vm == a ? b : a; }          // الجهاز الآخر في القيد الثنائي
    int first() const { return a; }                   // الجهاز الأول
    // لا نحكم على القيد قبل إسناد كل أجهزته.
    bool isSatisfied(const Assignment& s) const {     // هل القيد محقق في الإسناد s؟
        if (!s.isAssigned(a) || (isBinary() && !s.isAssigned(b))) return true;   // إسناد ناقص: لا مخالفة بعد
        return holds(s);                              // الإسناد كامل: نستدعي قاعدة الصنف الابن (Polymorphism)
    }                                                 // نهاية دالة isSatisfied
};                                                    // نهاية صنف Constraint

// Anti-Affinity: الجهازان يجب أن يكونا على Rack مختلفين.
class NotEqualConstraint : public Constraint {        // ابن يرث من Constraint
protected:                                            // دالة القاعدة
    bool holds(const Assignment& s) const { return s.get(varA()) != s.get(varB()); }   // الـ Rack مختلف
public:                                               // دوال عامة
    NotEqualConstraint(const string& n, int x, int y) : Constraint(n, x, y) {}   // المُنشئ يمرر البيانات للأب
};                                                    // نهاية الصنف

// Capacity Control: الجهازان لا يكونان معًا على الـ Rack المحدد.
class NotBothOnConstraint : public Constraint {       // ابن يرث من Constraint
private:                                              // بيانات خاصة
    int rack;                                         // الـ Rack الممنوع اجتماعهما عليه
protected:                                            // دالة القاعدة
    bool holds(const Assignment& s) const { return !(s.get(varA()) == rack && s.get(varB()) == rack); }   // ليسا معًا عليه
public:                                               // دوال عامة
    NotBothOnConstraint(const string& n, int x, int y, int r) : Constraint(n, x, y), rack(r) {}   // المُنشئ
};                                                    // نهاية الصنف

// Network Isolation: الجهاز لا يكون على الـ Rack المحدد.
class NotOnConstraint : public Constraint {           // ابن يرث من Constraint
private:                                              // بيانات خاصة
    int rack;                                         // الـ Rack الممنوع
protected:                                            // دالة القاعدة
    bool holds(const Assignment& s) const { return s.get(varA()) != rack; }   // ليس على هذا الـ Rack
public:                                               // دوال عامة
    NotOnConstraint(const string& n, int x, int r) : Constraint(n, x), rack(r) {}   // المُنشئ (قيد أحادي)
};                                                    // نهاية الصنف

// الجهاز يكون فقط على الـ Rack المحدد (يُستعمل في التجربتين 5 و 6).
class OnlyOnConstraint : public Constraint {          // ابن يرث من Constraint
private:                                              // بيانات خاصة
    int rack;                                         // الـ Rack الوحيد المسموح
protected:                                            // دالة القاعدة
    bool holds(const Assignment& s) const { return s.get(varA()) == rack; }   // يجب أن يكون عليه
public:                                               // دوال عامة
    OnlyOnConstraint(const string& n, int x, int r) : Constraint(n, x), rack(r) {}   // المُنشئ (قيد أحادي)
};                                                    // نهاية الصنف

// --------------------------------------------------------------------- CSP
// المسألة كاملة (X, D, C). كل متغير نطاقه كل الـ Racks.
class CSP {                                           // صنف المسألة
private:                                              // بيانات خاصة
    vector<Variable> vars;                            // المتغيرات X
    vector<string> rackNames;                         // أسماء الـ Racks (النطاق D)
    vector< shared_ptr<Constraint> > cons;            // القيود C (مؤشرات ذكية لدعم الوراثة)
public:                                               // دوال عامة
    CSP(const vector<string>& varNames, const vector<string>& racks) : rackNames(racks) {   // المُنشئ: أسماء الأجهزة والـ Racks
        for (size_t i = 0; i < varNames.size(); i++)  // نمر على أسماء الأجهزة
            vars.push_back(Variable(varNames[i]));    // ننشئ متغيرًا لكل اسم
    }                                                 // نهاية المُنشئ
    void addConstraint(shared_ptr<Constraint> c) { cons.push_back(c); }   // إضافة قيد
    bool removeConstraint(const string& name) {       // حذف قيد بالاسم
        for (size_t i = 0; i < cons.size(); i++)      // نمر على القيود
            if (cons[i]->getName() == name) { cons.erase(cons.begin() + i); return true; }   // وجدناه: نحذفه
        return false;                                 // لم نجده
    }                                                 // نهاية دالة الحذف
    bool isConsistent(const Assignment& s) const {    // هل كل القيود محققة؟
        for (size_t i = 0; i < cons.size(); i++)      // نمر على القيود
            if (!cons[i]->isSatisfied(s)) return false;   // قيد مخالف: الإسناد مرفوض
        return true;                                  // لا مخالفات
    }                                                 // نهاية الدالة
    int getNumVars() const { return (int)vars.size(); }          // عدد الأجهزة
    int getNumRacks() const { return (int)rackNames.size(); }    // عدد الـ Racks
    int getConstraintCount() const { return (int)cons.size(); }  // عدد القيود
    const Constraint& getConstraint(int i) const { return *cons[i]; }   // قيد برقمه (للقراءة فقط)
    string getVarName(int i) const { return vars[i].getName(); }        // اسم الجهاز
    string getRackName(int r) const { return rackNames[r]; }            // اسم الـ Rack
    void print() const {                              // طباعة المسألة
        cout << "Variables (X):";                     // عنوان المتغيرات
        for (size_t i = 0; i < vars.size(); i++) cout << " " << vars[i].getName();   // أسماء الأجهزة
        cout << "\nDomain (D) of every variable:";    // عنوان النطاق
        for (size_t r = 0; r < rackNames.size(); r++) cout << " " << rackNames[r];   // أسماء الـ Racks
        cout << "\nConstraints (C):\n";               // عنوان القيود
        for (size_t i = 0; i < cons.size(); i++) cout << "  " << i + 1 << ") " << cons[i]->getName() << endl;   // القيود مرقمة
    }                                                 // نهاية print
};                                                    // نهاية صنف CSP

// ------------------------------------------------------------------ Solver
// الخوارزميتان + العدّادات. يعمل الـ Solver على نسخة خاصة به من المسألة.
class Solver {                                        // صنف الحلّال
private:                                              // بيانات ودوال خاصة
    CSP csp;                                          // نسخة من المسألة
    Assignment current;                               // الإسناد الذي نبنيه الآن
    Assignment firstSolution;                         // أول حل وُجد
    int nodes, backtracks, solutions;                 // عدّادات: العقد، التراجعات، الحلول
    bool traceOn;                                     // هل نطبع خطوات التتبع؟

    void say(const string& text) const { if (traceOn) cout << "    " << text << endl; }   // طباعة سطر تتبع
    string show(int vm, int r) const { return csp.getVarName(vm) + " = " + csp.getRackName(r); }   // نص مثل VM1 = Rack A

    void saveSolution() {                             // عند الوصول إلى حل كامل
        if (solutions == 0) firstSolution = current;  // نحفظ أول حل فقط
        solutions++;                                  // نزيد عدد الحلول
        say("Solution found");                        // سطر تتبع
    }                                                 // نهاية saveSolution

    // Backtracking العادي: أول متغير غير مسند، ونفحص القيود بعد كل إسناد.
    bool naive(bool findAll) {                        // findAll=true: نبحث عن كل الحلول
        if (current.isComplete()) { saveSolution(); return true; }   // إسناد كامل = حل
        int vm = 0;                                   // نبدأ من أول جهاز
        while (current.isAssigned(vm)) vm++;          // نصل إلى أول جهاز غير مسند
        bool found = false;                           // هل وجدنا حلًا في هذا الفرع؟
        for (int r = 0; r < csp.getNumRacks(); r++) { // نجرب كل Rack
            current.set(vm, r);                       // نسند القيمة
            nodes++;                                  // عقدة جديدة في شجرة البحث
            say("Try " + show(vm, r));                // سطر تتبع
            bool ok = false;                          // نتيجة هذا الفرع
            if (csp.isConsistent(current)) ok = naive(findAll);   // لا مخالفة: نكمل بشكل تعاودي
            else say("  violates a constraint -> backtrack");     // مخالفة: نتراجع
            current.unset(vm);                        // نلغي الإسناد (التراجع)
            if (!ok) backtracks++;                    // الفرع فشل: نعد تراجعًا
            else { found = true; if (!findAll) return true; }     // نجح: نتوقف إن كنا نريد أول حل فقط
        }                                             // نهاية حلقة القيم
        return found;                                 // نُرجع هل وجدنا حلًا
    }                                                 // نهاية naive

    // MRV: المتغير غير المسند الذي له أقل عدد قيم متبقية.
    int chooseMRV(const vector<Domain>& domains) const {   // نختار متغيرًا
        int best = -1;                                // أفضل متغير حتى الآن
        for (int i = 0; i < csp.getNumVars(); i++)    // نمر على كل الأجهزة
            if (!current.isAssigned(i) && (best == -1 || domains[i].size() < domains[best].size())) best = i;   // الأقل قيمًا يفوز (عند التعادل الأصغر رقمًا)
        return best;                                  // نُرجع المتغير المختار
    }                                                 // نهاية chooseMRV

    // Forward Checking: نحذف من نطاق كل جار غير مسند القيم التي تخالف قيدًا مع المتغير الذي أُسند للتو.
    bool forwardCheck(int vm, vector<Domain>& domains) {   // تُرجع false إذا وصلنا لطريق مسدود
        for (int c = 0; c < csp.getConstraintCount(); c++) {   // نمر على القيود
            const Constraint& k = csp.getConstraint(c);        // القيد الحالي
            if (!k.isBinary() || !k.involves(vm)) continue;    // نهتم بالقيود الثنائية التي تخص vm فقط
            int nb = k.other(vm);                     // الجار (الجهاز الآخر)
            if (current.isAssigned(nb)) continue;     // الجار المسند لا يُقلَّم
            for (int r = 0; r < csp.getNumRacks(); r++) {      // نجرب كل قيمة للجار
                if (!domains[nb].has(r)) continue;    // القيمة محذوفة سابقًا
                current.set(nb, r);                   // نجرب القيمة مؤقتًا
                bool ok = k.isSatisfied(current);     // هل تحقق القيد؟
                current.unset(nb);                    // نلغي التجربة المؤقتة
                if (!ok) { domains[nb].remove(r); say("  forward checking removes " + show(nb, r)); }   // نحذف القيمة المخالفة
            }                                         // نهاية حلقة القيم
            if (domains[nb].size() == 0) {            // نطاق الجار أصبح فارغًا
                say("  domain of " + csp.getVarName(nb) + " is empty -> dead end");   // سطر تتبع
                return false;                         // طريق مسدود: نتراجع فورًا
            }                                         // نهاية الشرط
        }                                             // نهاية حلقة القيود
        return true;                                  // لا طريق مسدود
    }                                                 // نهاية forwardCheck

    // القيود الأحادية تُطبَّق على النطاقات قبل بدء البحث.
    void applyUnary(vector<Domain>& domains) {        // تقليم النطاقات بالقيود الأحادية
        for (int c = 0; c < csp.getConstraintCount(); c++) {   // نمر على القيود
            const Constraint& k = csp.getConstraint(c);        // القيد الحالي
            if (k.isBinary()) continue;               // نتجاهل الثنائي هنا
            int vm = k.first();                       // الجهاز الوحيد في القيد
            for (int r = 0; r < csp.getNumRacks(); r++) {      // نجرب كل قيمة
                if (!domains[vm].has(r)) continue;    // محذوفة سابقًا
                current.set(vm, r);                   // نجرب القيمة مؤقتًا
                if (!k.isSatisfied(current)) { domains[vm].remove(r); say("unary constraint removes " + show(vm, r)); }   // نحذفها إن خالفت
                current.unset(vm);                    // نلغي التجربة
            }                                         // نهاية حلقة القيم
        }                                             // نهاية حلقة القيود
    }                                                 // نهاية applyUnary

    // Backtracking + MRV + Forward Checking.
    bool smart(const vector<Domain>& domains, bool findAll) {   // domains للقراءة فقط (const)
        if (current.isComplete()) { saveSolution(); return true; }   // إسناد كامل = حل
        int vm = chooseMRV(domains);                  // MRV يختار المتغير
        say("MRV selects " + csp.getVarName(vm) + " (remaining values = " + to_string(domains[vm].size()) + ")");   // سطر تتبع
        bool found = false;                           // هل وجدنا حلًا في هذا الفرع؟
        for (int r = 0; r < csp.getNumRacks(); r++) { // نجرب القيم المتبقية
            if (!domains[vm].has(r)) continue;        // نتخطى القيم المحذوفة
            current.set(vm, r);                       // نسند القيمة
            nodes++;                                  // عقدة جديدة
            say("Try " + show(vm, r));                // سطر تتبع
            vector<Domain> newDomains = domains;      // نسخة خاصة: يرجع الحذف تلقائيًا عند التراجع
            bool ok = false;                          // نتيجة الفرع
            if (forwardCheck(vm, newDomains)) ok = smart(newDomains, findAll);   // لا طريق مسدود: نكمل تعاوديًا
            current.unset(vm);                        // نلغي الإسناد (التراجع)
            if (!ok) backtracks++;                    // الفرع فشل: نعد تراجعًا
            else { found = true; if (!findAll) return true; }   // نجح: نتوقف إن كنا نريد أول حل فقط
        }                                             // نهاية حلقة القيم
        return found;                                 // نُرجع هل وجدنا حلًا
    }                                                 // نهاية smart

    void reset() {                                    // تصفير العدّادات قبل كل بحث
        nodes = backtracks = solutions = 0;           // العدّادات = 0
        current = Assignment(csp.getNumVars());       // إسناد فارغ جديد
        firstSolution = Assignment(csp.getNumVars()); // أول حل فارغ
    }                                                 // نهاية reset
public:                                               // دوال عامة
    Solver(const CSP& problem)                        // المُنشئ: يأخذ المسألة
        : csp(problem), current(problem.getNumVars()), firstSolution(problem.getNumVars()),   // نسخة من المسألة وإسنادان فارغان
          nodes(0), backtracks(0), solutions(0), traceOn(false) {}   // العدّادات صفر والتتبع مغلق
    void setTrace(bool on) { traceOn = on; }          // تشغيل/إيقاف التتبع
    void solveNaive(bool findAll) { reset(); naive(findAll); }   // حل بالخوارزمية العادية
    void solveWithHeuristics(bool findAll) {          // حل بـ MRV + Forward Checking
        reset();                                      // نصفّر العدّادات
        vector<Domain> domains(csp.getNumVars(), Domain(csp.getNumRacks()));   // نطاق كامل لكل جهاز
        applyUnary(domains);                          // نطبق القيود الأحادية على النطاقات
        for (int i = 0; i < csp.getNumVars(); i++)    // نفحص النطاقات
            if (domains[i].size() == 0) return;       // نطاق فارغ = لا حل
        smart(domains, findAll);                      // نبدأ البحث
    }                                                 // نهاية solveWithHeuristics
    int getNodes() const { return nodes; }            // عدد العقد
    int getBacktracks() const { return backtracks; }  // عدد التراجعات
    int getSolutions() const { return solutions; }    // عدد الحلول
    void printFirstSolution() const {                 // طباعة أول حل
        if (solutions == 0) { cout << "  No solution exists\n"; return; }   // لا يوجد حل
        for (int i = 0; i < csp.getNumVars(); i++) cout << "  " << show(i, firstSolution.get(i)) << endl;   // سطر لكل جهاز
    }                                                 // نهاية الدالة
};                                                    // نهاية صنف Solver

// -------------------------------------------------------- ScenarioBuilder
// يبني التجارب الست. كل تجربة تعدّل قيدًا من المسألة الأصلية.
class ScenarioBuilder {                               // صنف بناء التجارب
private:                                              // بيانات خاصة
    string antiAffinity, capacityControl, networkIsolation;   // أسماء القيود الثلاثة
    vector<string> scenarioNames;                     // أسماء التجارب الست
public:                                               // دوال عامة
    ScenarioBuilder()                                 // المُنشئ
        : antiAffinity("Anti-Affinity: VM1 and VM2 on different racks"),                // اسم قيد Anti-Affinity
          capacityControl("Capacity Control: VM3 and VM4 not both on Rack C"),           // اسم قيد Capacity Control
          networkIsolation("Network Isolation: VM4 on Rack A or Rack B") {               // اسم قيد Network Isolation
        scenarioNames.push_back("1. Original problem (3 constraints)");                  // التجربة 1
        scenarioNames.push_back("2. Remove Capacity Control");                           // التجربة 2
        scenarioNames.push_back("3. Remove Network Isolation");                          // التجربة 3
        scenarioNames.push_back("4. Remove Anti-Affinity");                              // التجربة 4
        scenarioNames.push_back("5. Change Network Isolation: VM4 only on Rack C");      // التجربة 5
        scenarioNames.push_back("6. VM3 and VM4 both only on Rack C");                  // التجربة 6
    }                                                 // نهاية المُنشئ
    int count() const { return (int)scenarioNames.size(); }   // عدد التجارب
    string name(int s) const { return scenarioNames[s - 1]; } // اسم التجربة رقم s

    CSP build(int s) const {                          // بناء مسألة التجربة رقم s
        vector<string> vms, racks;                    // أسماء الأجهزة والـ Racks
        for (int i = 1; i <= 4; i++) vms.push_back("VM" + to_string(i));          // VM1 .. VM4
        for (char c = 'A'; c <= 'C'; c++) racks.push_back(string("Rack ") + c);   // Rack A .. Rack C
        CSP p(vms, racks);                            // ننشئ المسألة (الأجهزة 0..3 والـ Racks 0..2)
        p.addConstraint(make_shared<NotEqualConstraint>(antiAffinity, 0, 1));     // VM1 != VM2
        p.addConstraint(make_shared<NotBothOnConstraint>(capacityControl, 2, 3, 2));   // VM3 و VM4 ليسا معًا على Rack C
        p.addConstraint(make_shared<NotOnConstraint>(networkIsolation, 3, 2));    // VM4 ليس على Rack C
        if (s == 2) p.removeConstraint(capacityControl);    // التجربة 2: حذف Capacity Control
        if (s == 3) p.removeConstraint(networkIsolation);   // التجربة 3: حذف Network Isolation
        if (s == 4) p.removeConstraint(antiAffinity);       // التجربة 4: حذف Anti-Affinity
        if (s >= 5) {                                 // التجربتان 5 و 6
            p.removeConstraint(networkIsolation);     // نحذف القيد القديم
            p.addConstraint(make_shared<OnlyOnConstraint>("Network Isolation: VM4 only on Rack C", 3, 2));   // VM4 فقط على Rack C
        }                                             // نهاية الشرط
        if (s == 6) p.addConstraint(make_shared<OnlyOnConstraint>("Added: VM3 only on Rack C", 2, 2));   // التجربة 6: VM3 فقط على Rack C
        return p;                                     // نُرجع المسألة
    }                                                 // نهاية build
};                                                    // نهاية صنف ScenarioBuilder

// -------------------------------------------------------------- Experiment
// يشغّل تتبع المسألة الأصلية ومقارنة التجارب الست.
class Experiment {                                    // صنف التجربة
private:                                              // بيانات ودوال خاصة
    int timingRuns;                                   // عدد مرات التشغيل لحساب متوسط الزمن
    ScenarioBuilder builder;                          // كائن بناء التجارب

    // متوسط زمن الحل بالميكروثانية.
    double averageTime(const CSP& p, bool smartMode, bool findAll) const {   // smartMode: MRV+FC أم العادية
        int check = 0;                                // متغير يمنع المترجم من حذف الحلقة
        auto start = chrono::high_resolution_clock::now();   // لحظة البداية
        for (int i = 0; i < timingRuns; i++) {        // نكرر الحل عدة مرات
            Solver s(p);                              // حلّال جديد
            if (smartMode) s.solveWithHeuristics(findAll); else s.solveNaive(findAll);   // نختار الخوارزمية
            check += s.getNodes();                    // نستعمل النتيجة
        }                                             // نهاية التكرار
        auto end = chrono::high_resolution_clock::now();     // لحظة النهاية
        if (check < 0) cout << check;                 // لن يحدث أبدًا، فقط يمنع حذف الحلقة
        return chrono::duration<double, micro>(end - start).count() / timingRuns;   // المتوسط بالميكروثانية
    }                                                 // نهاية averageTime
    void printRow(const string& mode, const string& algorithm, const Solver& s, double us) const {   // طباعة صف نتائج
        cout << mode << "\t" << algorithm << "\t" << s.getNodes() << "\t" << s.getBacktracks()   // الوضع والخوارزمية والعقد والتراجعات
             << "\t" << s.getSolutions() << "\t" << us << endl;                                  // الحلول والزمن
    }                                                 // نهاية printRow
public:                                               // دوال عامة
    Experiment(int runs) : timingRuns(runs) {}        // المُنشئ: عدد مرات قياس الزمن

    void run() const {                                // تشغيل كل التجارب
        cout << "===== Server Farm Workload Allocation (CSP) =====\n";   // عنوان البرنامج
        CSP original = builder.build(1);              // المسألة الأصلية
        original.print();                             // نطبعها (X, D, C)

        Solver demo(original);                        // حلّال للتتبع على المسألة الأصلية
        demo.setTrace(true);                          // نشغّل التتبع
        cout << "\n--- Naive backtracking (first solution) ---\n";   // عنوان
        demo.solveNaive(false);                       // أول حل بالعادية
        demo.printFirstSolution();                    // نطبع الحل
        cout << "  nodes = " << demo.getNodes() << ", backtracks = " << demo.getBacktracks() << endl;   // العدّادات
        cout << "\n--- MRV + Forward Checking (first solution) ---\n";   // عنوان
        demo.solveWithHeuristics(false);              // أول حل بـ MRV+FC
        demo.printFirstSolution();                    // نطبع الحل
        cout << "  nodes = " << demo.getNodes() << ", backtracks = " << demo.getBacktracks() << endl;   // العدّادات

        cout << "\n===== Comparison: naive vs MRV + Forward Checking =====\n";   // عنوان المقارنة
        cout.setf(ios::fixed);                        // طباعة الأرقام بصيغة ثابتة
        cout.precision(2);                            // رقمان بعد الفاصلة
        for (int s = 1; s <= builder.count(); s++) {  // نمر على التجارب الست
            CSP p = builder.build(s);                 // نبني مسألة التجربة
            cout << "\nScenario " << builder.name(s) << endl;   // اسم التجربة
            cout << "Mode\tAlgorithm\tNodes\tBacktracks\tSolutions\tTime(us)\n";   // رؤوس الجدول
            Solver naiveFirst(p), smartFirst(p), naiveAll(p), smartAll(p);   // أربعة حلّالات
            naiveFirst.solveNaive(false);  smartFirst.solveWithHeuristics(false);   // أول حل: عادية و MRV+FC
            naiveAll.solveNaive(true);     smartAll.solveWithHeuristics(true);      // كل الحلول: عادية و MRV+FC
            printRow("First", "Naive", naiveFirst, averageTime(p, false, false));   // صف: أول حل، عادية
            printRow("First", "MRV+FC", smartFirst, averageTime(p, true, false));   // صف: أول حل، MRV+FC
            printRow("All", "Naive", naiveAll, averageTime(p, false, true));        // صف: كل الحلول، عادية
            printRow("All", "MRV+FC", smartAll, averageTime(p, true, true));        // صف: كل الحلول، MRV+FC
            if (naiveAll.getSolutions() == smartAll.getSolutions())   // فحص ذاتي: نفس عدد الحلول؟
                cout << "Cross-check: both algorithms found the same number of solutions\n";   // نجح الفحص
            else                                      // وإلا
                cout << "Cross-check FAILED: the algorithms disagree (a bug!)\n";   // فشل الفحص: يوجد خطأ
        }                                             // نهاية حلقة التجارب
    }                                                 // نهاية run
};                                                    // نهاية صنف Experiment

int main() {                                          // نقطة بداية البرنامج
    Experiment experiment(20000);                     // ننشئ كائن التجربة (20000 تشغيل لقياس الزمن)
    experiment.run();                                 // نشغّل كل شيء
    return 0;                                         // انتهى البرنامج بنجاح
}                                                     // نهاية main
