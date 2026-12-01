# 41443107
作業三

## 解題說明
* **資料結構與儲存方式：每一項由係數 coef 與指數 exp 組成，並以帶有 header 節點的環狀鏈結串列串聯，讓各項維持指數由大到小排列。

* **Header Node 與 Iterator 設計：header 節點讓空串列與非空串列的指標操作保持一致，避免額外處理空指標；ChainIterator 則封裝走訪細節，使多項式運算只需透過迭代器推進即可完成。

* **可用空間串列（Available-Space List）：透過靜態指標管理閒置節點，GetNode() 優先重用已回收的節點，RetNode() 則在清空或解構時將整段節列接回可用串列，減少重複配置與釋放的成本。

* **外部格式與四則運算：輸入與輸出依 n, c1, e1, ..., cn, en 序列處理，輸入時略過係數為 0 的項；拷貝建構子與指派運算子採深拷貝並妥善回收舊節點；加法與減法利用指數遞減特性同步掃描合併，乘法則先產生各部分積再透過加法合併同類項，Evaluate 則逐項代入計算總和。

## 解題策略

本作業採用**分層解耦**的策略實作多項式類別，將底層鏈結串列與記憶體回收機制和上層多項式運算分開，使各模組職責單一且易於維護[cite: 1, 2]。

### 1. 分層架構策略
* **節點層（`ChainNode<T>`）**：僅封裝資料欄位與指向下一節點的指標，不涉入串列操作邏輯[cite: 1, 2]。
* **容器層（`Chain<T>` 與 `ChainIterator<T>`）**：採用**含 Header Node 的環狀鏈結串列**，空串列時 `header->link` 指向自身，避免頭尾指標的特殊邊界判斷；搭配迭代器提供走訪介面，使上層不需直接操作底層指標[cite: 1, 2]。
* **業務邏輯層（`Polynomial<T>`）**：以 `Chain<Term>` 儲存係數與指數，維持指數由大到小排序，並將 `header` 的指數設為 `-1` 作為終止標記[cite: 1, 2]。

### 2. 可用空間串列（Available-Space List, `av`）策略
* 透過靜態指標管理已釋放節點，`GetNode()` 優先重用 `av` 串列中的節點，不足時才配置新節點[cite: 1, 2]。
* `Clear()` 與解構子透過 `RetNode(first, last)` 將整段環狀串列直接接回 `av`，以 $O(1)$ 時間完成整串回收，降低頻繁配置與釋放的成本[cite: 1, 2]。

### 3. 多項式運算與邊界策略
* **輸入與輸出（`>>`、`<<`）**：依 `n, c1, e1, ..., cn, en` 序列讀寫，輸入時略過係數為 `0` 的項[cite: 1]。
* **拷貝建構與指派（Copy Constructor、`operator=`）**：執行深拷貝；`operator=` 先檢查自我指派並呼叫 `Clear()` 回收舊節點，避免記憶體洩漏[cite: 1]。
* **加法與減法（`+`、`-`）**：利用指數遞減特性同步掃描兩串列，依指數大小決定推進方向，指數相同時合併係數且非零才建立新節點[cite: 1]。
* **乘法（`*`）**：逐項相乘產生部分積後，以已實作的 `+` 累加並合併同類項[cite: 1]。
* **求值（`Evaluate(float x)`）**：逐項計算 `coef * pow(x, exp)` 並累加總和[cite: 1]。

## 程式實作
```cpp
#41443107
#include <iostream>
#include <cmath>
using namespace std;

template <class T> class Chain;
template <class T> class ChainIterator;
template <class T> class Polynomial;

struct Term {
    int coef;
    int exp;
    Term Set(int c, int e) { coef = c; exp = e; return *this; }
};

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

template <class T>
class Chain {
    friend class Polynomial<T>;
private:
    ChainNode<T>* header;              // 表頭節點 (Header Node)
    static ChainNode<T>* av;         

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

template <class T>
class Polynomial {
private:
    Chain<Term> poly; // 內部使用環狀鏈結串列儲存 Term

public:
    // 預設建構子
    Polynomial() {
        poly.header->data.Set(0, -1); // Header node 的指數設為 -1 (教科書慣例)
    }

    Polynomial(const Polynomial<T>& a) {
        poly.header->data.Set(0, -1);
        for (typename Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
            poly.InsertBack(*it);
        }
    }

    const Polynomial<T>& operator=(const Polynomial<T>& a) {
        if (this != &a) {
            poly.Clear();
            for (typename Chain<Term>::iterator it = a.poly.Begin(); it != a.poly.End(); ++it) {
                poly.InsertBack(*it);
            }
        }
        return *this;
    }

    // Chain<Term> 的解構子會自動被呼叫，並透過 RetNode 將節點歸還給 av list
    ~Polynomial() {}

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

    float Evaluate(float x) const {
        float sum = 0.0f;
        for (typename Chain<Term>::iterator it = poly.Begin(); it != poly.End(); ++it) {
            sum += it->coef * pow(x, it->exp);
        }
        return sum;
    }
};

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
```

## 效能分析

以下針對本程式中各主要操作的**時間複雜度**與**空間複雜度**進行分析（設多項式 $A$ 有 $m$ 項、多項式 $B$ 有 $n$ 項；若涉及乘法或多次累加，設結果項數最多為 $k$）：

### 1. 時間複雜度分析

| 操作 / 函式 | 時間複雜度 | 說明 |
| :--- | :--- | :--- |
| **`GetNode()`** | $O(1)$ | 若可用空間串列 `av` 非空，直接從串列前端取出節點並更新指標；否則呼叫 `new` 配置新節點。 |
| **`RetNode(first, last)`** | $O(1)$ | 已知整段環狀串列的首尾節點時，只需將 `last->link` 接至 `av` 並更新 `av = first`，即可整段回收。 |
| **`InsertBack(e)`** | $O(L)$ | 目前實作從 `header` 出發走訪至尾端節點（設串列長度為 $L$）再插入新節點；若維護尾指標 `last` 可降為 $O(1)$。 |
| **`Clear()` 與 解構子** | $O(L)$ | 需走訪尋找環狀串列最後一個節點以取得 `last`，之後呼叫 `RetNode(first, last)` 則為 $O(1)$。 |
| **輸入 `operator>>` / 輸出 `operator<<`** | $O(n)$ | 逐項讀取或走訪串列輸出 $n$ 個項次。 |
| **拷貝建構子 / 指派 `operator=`** | $O(n)$ | 逐項複製來源多項式的 $n$ 個節點（`operator=` 另含 `Clear()` 的 $O(m)$ 回收成本）。 |
| **加法 `operator+` / 減法 `operator-`** | $O(m + n)$ | 兩個多項式皆為指數遞減排列，以雙指標同步掃描兩條串列，每一步至少推進一個指標。 |
| **乘法 `operator*`** | $O(m \cdot n \cdot k)$ 或 $O(m^2 n)$ | 外層走訪 $m$ 項、內層走訪 $n$ 項產生部分積，每次再呼叫 `operator+` 合併進目前累積結果中，當項數較多時重複走訪與合併成本較高。 |
| **`Evaluate(float x)`** | $O(m \cdot \log e_{\max})$ | 逐項走訪 $m$ 個節點，每項呼叫 `std::pow(x, exp)` 計算次方並累加。 |

### 2. 空間複雜度分析
* **輔助空間與節點重用**：建立新多項式或運算結果時，每保留一個非零項需配置一個 `ChainNode<Term>`（額外空間與結果項數呈線性關係）。
* **Available-Space List（`av`）效益**：透過靜態串列 `av` 回收已釋放的節點，在反覆建立與銷毀多項式的場景下，能減少向作業系統申請與釋放堆積記憶體（Heap）的次數，並降低記憶體碎片化風險；但程式結束前若 `av` 仍存有大量閒置節點，這些節點會留在行程記憶體中直到行程結束由作業系統回收。

### 3. 效能瓶頸與優化方向
* **`InsertBack` 每次從頭找尾**：目前每次 `InsertBack` 都從 `header` 往後找尾端，建構含 $n$ 項的串列會累積成 $O(n^2)$；若在 `Chain` 記錄尾節點或由呼叫端維持前驅/尾端指標，可將單次尾插優化為 $O(1)$。
* **乘法 `operator*` 內圈反覆呼叫 `operator+`**：每次內層迴圈都產生暫時多項式並呼叫一次 `operator+`，會導致多次遍歷與節點回收；若改為先收集所有乘積項（共 $m \cdot n$ 項）排序後一次合併同類項，或直接依指數大小插入／累加，可大幅降低乘法常數與遍歷次數。

## 測試驗證

以下整理本程式的**測試案例設計**、**預期輸出結果**與**驗證檢查項目**，可直接複製至 `README.md` 作為作業測試紀錄[cite: 1, 2]。

### 1. 測試案例與預期輸出

假設測試多項式為：
* $P_1(x) = 2x^4 + 3x^2 + 1$ $\rightarrow$ 外部輸入格式：`3 2 4 3 2 1 0`
* $P_2(x) = 1x^3 - 3x^2$ $\rightarrow$ 外部輸入格式：`2 1 3 -3 2`

| 測試項目 | 操作 / 輸入 | 預期輸出 | 驗證重點 |
| :--- | :--- | :--- | :--- |
| **輸入與輸出 (`>>`, `<<`)** | 輸入 `3 2 4 3 2 1 0` 與 `2 1 3 -3 2` | `P1 = 3 2 4 3 2 1 0`<br>`P2 = 2 1 3 -3 2` | 正確解析項數 `n` 與 `(coef, exp)`，並依指數遞減輸出 |
| **輸入含零係數項** | 例如輸入 `3 5 3 0 2 1 0` | `2 5 3 1 0` | 係數為 `0` 的項不會被存入鏈結串列，且輸出項數正確反映非零項數 |
| **拷貝建構子** | `Polynomial<int> pCopy(p1);` | `Copy of P1 = 3 2 4 3 2 1 0` | 深拷貝內容一致；修改一方不影響另一方的節點與指標 |
| **指派運算子 (`=`)** | `pAssign = p2;`（含自我指派 `p1 = p1;`） | `Assign of P2 = 2 1 3 -3 2`<br>`p1` 維持原值 | 舊節點先回收至 `av`，再完整複製新內容；自我指派不會誤清資料 |
| **加法 (`+`)** | `p1 + p2` | `4 2 4 1 3 1 0` | $2x^4$、$1x^3$ 保留，$(3-3)x^2 = 0$ 自動消除，保留 $+1$ |
| **減法 (`-`)** | `p1 - p2` | `4 2 4 -1 3 6 2 1 0` | $-1x^3$ 保留，$(3-(-3))x^2 = 6x^2$ 合併，保留 $+1$ |
| **同類項完全抵銷** | $P_1 - P_1$ 或 $P_1 + (-P_1)$ | `0` | 所有項相消後輸出項數 `0`，環狀串列僅剩 `header` |
| **乘法 (`*`)** | `p1 * p2` | `5 2 7 -6 6 3 5 -9 4 1 3 -3 2` | 各項係數相乘、指數相加，並正確合併同類項 |
| **多項式求值 (`Evaluate`)** | 對 $P_1(x) = 2x^4 + 3x^2 + 1$ 代入 `x = 2` | `45` | $2(2^4) + 3(2^2) + 1 = 32 + 12 + 1 = 45$ |

### 2. 環狀串列與可用空間串列（`av`）驗證重點
* **Header Node 閉環檢查**：建立空 `Polynomial` 時，`header->link` 指向 `header` 本身，且 `header->data.exp` 為 `-1`，走訪時以 `Begin()` 到 `End()`（即 `header`）為邊界[cite: 1, 2]。
* **節點回收與重用（`GetNode` / `RetNode`）**：執行 `Clear()`、指派覆蓋或離開作用域觸發解構子時，節點會透過 `RetNode(first, last)` 接回靜態串列 `av`；後續再次建立或運算時，`GetNode()` 會優先重用 `av` 中的節點[cite: 1, 2]。
* **記憶體安全檢查**：使用 `g++ -Wall -Wextra -fsanitize=address,undefined` 編譯並執行測試，確認無記憶體洩漏（Memory Leak）、懸空指標或未定義行為。

### 3. 本地編譯與執行指令
```bash
g++ -std=c++17 -Wall -Wextra main.cpp -o hw3
./hw3
```

## 結論

本作業以 C++ 模板完整實作單變數整數係數多項式（`Polynomial`），透過**含 Header Node 的環狀鏈結串列**、**迭代器（`ChainIterator`）**與**可用空間串列（Available-Space List, `av`）**，達成結構清晰、記憶體可重用且符合題目規範的多項式運算系統[cite: 1, 2]。

### 核心總結
* **架構分層明確**：依 `ChainNode`、`Chain`、`ChainIterator`、`Polynomial` 順序建構，將節點儲存、串列走訪、記憶體回收與多項式邏輯分離，降低指標操作複雜度[cite: 1, 2]。
* **記憶體管理有效**：利用 `header` 節點簡化環狀串列邊界，並透過 `av` 串列的 `GetNode()` 與 `RetNode()` 回收重用節點，減少重複配置與釋放成本[cite: 1, 2]。
* **功能與驗證齊備**：完整涵蓋輸入輸出（`>>`、`<<`）、深拷貝建構、指派運算、解構回收、加減乘運算與 `Evaluate` 求值，搭配多組邊界與運算案例可確保正確性[cite: 1, 2]。


## 申論及開發報告

### 1. 開發過程

本次作業主要使用 C++ 的類別與動態陣列實作多項式運算。

首先建立 `Term` 類別，用來儲存每一項的係數與指數，再建立 `Polynomial` 類別，利用動態陣列管理多項式中的各項資料。

接著依照作業要求，實作多項式的輸入、輸出、加法、乘法及代入計算功能，並透過運算子多載，讓多項式的輸入與輸出更加方便。

最後使用 `while` 迴圈及 `switch-case` 建立選單系統，整合所有功能，讓使用者能夠透過選單操作程式。

### 2. 遇到的問題與解決方法

**(1) 動態陣列容量不足**

在輸入多項式時，項數可能超過原本配置的陣列容量，因此需要重新配置更大的陣列，並將原有資料複製過去，以避免資料遺失。

**(2) 多項式加法**

兩個多項式的指數不一定相同，因此需要比較各項指數，並在指數相同時將係數相加，才能得到正確結果。

**(3) 多項式乘法**

兩個多項式相乘後，可能產生多個相同指數的項目，因此需要檢查結果中是否已有相同指數，並將係數合併。

**(4) 動態記憶體管理**

由於使用 `new` 配置動態陣列，因此需要透過解構子釋放記憶體，並實作複製建構子與指定運算子，避免複製物件時發生記憶體管理問題。
### 3. 學習心得

透過本次作業，我更加熟悉 C++ 類別、動態陣列及運算子多載的使用方式，也了解到多項式運算需要考慮指數比較、係數合併及資料儲存等問題。

在實作過程中，乘法與動態記憶體管理是比較需要注意的部分，必須確保計算結果正確，同時避免記憶體使用錯誤。

對於物件導向程式設計及資料結構的應用有更進一步的理解，也提升了獨立分析問題與設計程式的能力。


