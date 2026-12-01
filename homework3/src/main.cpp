//41443107
#include <iostream>
#include <cmath>
using namespace std;

// 前置宣告
template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

// 定義多項式的每一項 (係數與指數)
struct Term {
    int coef;
    int exp;
    Term Set(int c, int e) { coef = c; exp = e; return *this; }
};

// ==========================================
// 1. template <class T> class ChainNode
// ==========================================
template <class T>
class ChainNode {
    friend class Chain<T>;
    friend class ChainIterator<T>;
    friend class Polynomial<T>;
private:
    T data;
    ChainNode<T>* link;
public:
    ChainNode(T element = T(), ChainNode<T>* next = nullptr)
        : data(element), link(next) {}
};

// ==========================================
// 3. template <class T> class ChainIterator
// ==========================================
template <class T>
class ChainIterator {
    friend class Chain<T>;
    friend class Polynomial<T>;
private:
    ChainNode<T>* current;
public:
    ChainIterator(ChainNode<T>* startNode = nullptr) : current(startNode) {}

    // 解參考運算子
    T& operator*() const { return current->data; }
    T* operator->() const { return &current->data; }

    // 前置與後置遞增運算子
    ChainIterator<T>& operator++() {
        current = current->link;
        return *this;
    }
    ChainIterator<T> operator++(int) {
        ChainIterator<T> old = *this;
        current = current->link;
        return old;
    }

    // 比較運算子
    bool operator!=(const ChainIterator<T>& right) const {
        return current != right.current;
    }
    bool operator==(const ChainIterator<T>& right) const {
        return current == right.current;
    }
};

// ==========================================
// 2 & 5. template <class T> class Chain (含 Available Lists)
// ==========================================
template <class T>
class Chain {
    friend class Polynomial<T>;
private:
    ChainNode<T>* header;              // 表頭節點 (Header Node)
    static ChainNode<T>* av;           // Available-Space List 指標 (加分項)

public:
    typedef ChainIterator<T> iterator;

    // 建構子：建立帶有 header node 的空環狀串列
    Chain() {
        header = GetNode();
        header->link = header;
    }

    // 解構子：將所有節點歸還給 av list
    ~Chain() {
        if (header) {
            ChainNode<T>* last = header;
            while (last->link != header) {
                last = last->link;
            }
            RetNode(header, last);
            header = nullptr;
        }
    }

    // --- Available-Space List 管理函式 (Section 4.5) ---
    static ChainNode<T>* GetNode() {
        ChainNode<T>* x;
        if (av) {
            x = av;
            av = av->link;
        } else {
            x = new ChainNode<T>();
        }
        return x;
    }

    static void RetNode(ChainNode<T>*& x) {
        x->link = av;
        av = x;
        x = nullptr;
    }

    // O(1) 時間將整條環狀串列歸還至 av list
    static void RetNode(ChainNode<T>* first, ChainNode<T>* last) {
        if (!first) return;
        last->link = av;
        av = first;
    }

    // 在串列尾端插入新節點
    void InsertBack(const T& e) {
        ChainNode<T>* newNode = GetNode();
        newNode->data = e;
        newNode->link = header;

        ChainNode<T>* last = header;
        while (last->link != header) {
            last = last->link;
        }
        last->link = newNode;
    }

    // 清除串列內容 (保留 header)
    void Clear() {
        if (header->link != header) {
            ChainNode<T>* first = header->link;
            ChainNode<T>* last = first;
            while (last->link != header) {
                last = last->link;
            }
            RetNode(first, last);
            header->link = header;
        }
    }

    iterator Begin() const { return iterator(header->link); }
    iterator End() const { return iterator(header); }
};

// 初始化靜態成員 av
template <class T>
ChainNode<T>* Chain<T>::av = nullptr;

// ==========================================
// 4. template <class T> class Polynomial
// ==========================================
template <class T>
class Polynomial {
private:
    Chain<Term> poly; // 內部使用環狀鏈結串列儲存 Term

public:
    // 預設建構子
    Polynomial() {
        poly.header->data.Set(0, -1); // Header node 的指數設為 -1 (教科書慣例)
    }

    // (c) Copy Constructor
    Polynomial(const Polynomial<T>& a) {
        poly.header->data.Set(0, -1);
        for (typename Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    // (d) Assignment Operator
    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            poly.Clear();
            for (typename Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

    // (e) Destructor
    // Chain<Term> 的解構子會自動被呼叫，並透過 RetNode 將節點歸還給 av list
    ~Polynomial() {}

    // (a) Input Operator >>
    // 格式: n, c1, e1, c2, e2, ..., cn, en
    friend istream& operator>>(istream& is, Polynomial<T>& x) {
        x.poly.Clear();
        int n;
        if (!(is >> n)) return is;
        for (int i = 0; i < n; ++i) {
            int c, e;
            is >> c >> e;
            if (c != 0) {
                Term temp;
                temp.Set(c, e);
                x.poly.InsertBack(temp);
            }
        }
        return is;
    }

    // (b) Output Operator <<
    friend ostream& operator<<(ostream& os, const Polynomial<T>& x) {
        // 計算非零項數
        int count = 0;
        for (typename Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            count++;
        }
        os << count;
        for (typename Chain<Term>::iterator it = x.poly.Begin(); it != x.poly.End(); ++it) {
            os << " " << it->coef << " " << it->exp;
        }
        return os;
    }

    // (f) Addition: *this + b
    Polynomial<T> operator+(const Polynomial<T>& b) const {
        Term temp;
        typename Chain<Term>::iterator ai = poly.Begin(), bi = b.poly.Begin();
        Polynomial<T> c;

        while (ai != poly.End() && bi != b.poly.End()) {
            if (ai->exp == bi->exp) {
                int sum = ai->coef + bi->coef;
                if (sum != 0) c.poly.InsertBack(temp.Set(sum, ai->exp));
                ai++; bi++;
            } else if (ai->exp < bi->exp) {
                c.poly.InsertBack(temp.Set(bi->coef, bi->exp));
                bi++;
            } else {
                c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
                ai++;
            }
        }
        while (ai != poly.End()) {
            c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
            ai++;
        }
        while (bi != b.poly.End()) {
            c.poly.InsertBack(temp.Set(bi->coef, bi->exp));
            bi++;
        }
        return c;
    }

    // (g) Subtraction: *this - b
    Polynomial<T> operator-(const Polynomial<T>& b) const {
        Term temp;
        typename Chain<Term>::iterator ai = poly.Begin(), bi = b.poly.Begin();
        Polynomial<T> c;

        while (ai != poly.End() && bi != b.poly.End()) {
            if (ai->exp == bi->exp) {
                int diff = ai->coef - bi->coef;
                if (diff != 0) c.poly.InsertBack(temp.Set(diff, ai->exp));
                ai++; bi++;
            } else if (ai->exp < bi->exp) {
                c.poly.InsertBack(temp.Set(-(bi->coef), bi->exp));
                bi++;
            } else {
                c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
                ai++;
            }
        }
        while (ai != poly.End()) {
            c.poly.InsertBack(temp.Set(ai->coef, ai->exp));
            ai++;
        }
        while (bi != b.poly.End()) {
            c.poly.InsertBack(temp.Set(-(bi->coef), bi->exp));
            bi++;
        }
        return c;
    }

    // (h) Multiplication: *this * b
    Polynomial<T> operator*(const Polynomial<T>& b) const {
        Polynomial<T> result;
        for (typename Chain<Term>::iterator ai = poly.Begin(); ai != poly.End(); ++ai) {
            Polynomial<T> partial;
            Term temp;
            for (typename Chain<Term>::iterator bi = b.poly.Begin(); bi != b.poly.End(); ++bi) {
                int newCoef = ai->coef * bi->coef;
                int newExp = ai->exp + bi->exp;
                if (newCoef != 0) {
                    partial.poly.InsertBack(temp.Set(newCoef, newExp));
                }
            }
            result = result + partial; // 利用已實作的加法合併同類項
        }
        return result;
    }

    // (i) Evaluate: 代入 x 求值
    float Evaluate(float x) const {
        float sum = 0.0f;
        for (typename Chain<Term>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            sum += it->coef * pow(x, it->exp);
        }
        return sum;
    }
};

// ==========================================
// 測試主程式 (Main Function)
// ==========================================
int main() {
    Polynomial<int> p1, p2;

    cout << "請輸入多項式 P1 (格式: 項數 係數1 指數1 係數2 指數2 ...):" << endl;
    cout << "範例輸入: 3 2 4 3 2 1 0  (代表 2x^4 + 3x^2 + 1)" << endl;
    cin >> p1;

    cout << "請輸入多項式 P2:" << endl;
    cout << "範例輸入: 2 1 3 -3 2     (代表 1x^3 - 3x^2)" << endl;
    cin >> p2;

    cout << "\n--- 測試結果 ---" << endl;
    cout << "P1 = " << p1 << endl;
    cout << "P2 = " << p2 << endl;

    // 測試拷貝建構子與指派運算子
    Polynomial<int> pCopy(p1);
    Polynomial<int> pAssign;
    pAssign = p2;
    cout << "Copy of P1 = " << pCopy << endl;
    cout << "Assign of P2 = " << pAssign << endl;

    // 測試四則運算
    Polynomial<int> pAdd = p1 + p2;
    Polynomial<int> pSub = p1 - p2;
    Polynomial<int> pMul = p1 * p2;

    cout << "P1 + P2 = " << pAdd << endl;
    cout << "P1 - P2 = " << pSub << endl;
    cout << "P1 * P2 = " << pMul << endl;

    // 測試求值
    float x;
    cout << "\n請輸入要代入 P1 的 x 值: ";
    cin >> x;
    cout << "P1(" << x << ") = " << p1.Evaluate(x) << endl;

    return 0;
}
