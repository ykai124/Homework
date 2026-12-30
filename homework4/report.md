# 41443107
作業四

## 解題說明

***

* **資料結構與儲存方式**
  稀疏矩陣的每個非零元素由列索引 `row`、欄索引 `col` 與數值 `val` 組成，並透過 `rowLink` 與 `colLink` 兩個指標，分別串接成依列分組（列內依欄遞增）與依行分組（行內依列遞增）的雙向循環鏈結串列（十字鏈結串列）。

* **共用表頭與哨兵節點設計**
  透過共用表頭節點 `head` 儲存矩陣維度資訊，並搭配 `rowHead` 與 `colHead` 兩組哨兵節點陣列作為各列、各行循環串列的起點，讓空列／空行與非空列／非空行的指標操作保持一致，避免額外處理空指標與頭尾特判。

* **節點插入與零值維護**
  `insertNode()` 依 `(row, col)` 遞增順序同步維護 `rowLink` 與 `colLink`；輸入或運算結果若為 `0` 則不建立節點，若既有節點更新後數值變為 `0`，會自動同時從列串列與行串列中移除並釋放記憶體，確保串列內只保留非零項並即時更新 `nnz`。

* **外部格式與矩陣運算**
  輸入與輸出依「列數、欄數、非零項數」及逐筆 `(row, col, val)` 三元組順序處理；拷貝建構子與指派運算子採深拷貝並防止自我賦值；加法與減法利用各列已排序的特性以雙指標同步掃描合併，乘法透過單列累加陣列 `acc` 彙整內積後只寫入非零結果，`Transpose()` 則交換列欄索引並重建轉置矩陣。

## 解題策略

***

本作業採用**結構化封裝與模組拆解**策略實作稀疏矩陣類別 `Matrix`，在僅使用 `<cstring>` 與 `<iostream>` 的限制下，將節點定義、雙向循環串列維護、記憶體回收與矩陣運算收斂於同一套介面中。

### 1. 節點與表頭策略
* **節點層（`Node`）**：封裝 `row`、`col`、`val` 與 `rowLink`、`colLink`，建構時預設自環，簡化循環串列初始化。
* **共用表頭與哨兵層（`head`、`rowHead`、`colHead`）**：`head` 儲存矩陣維度資訊；`rowHead` 與 `colHead` 各自作為列與行的哨兵節點，讓空列／空行與非空列／非空行共用同一套走訪與插入邏輯。

### 2. 串列維護與生命週期策略
* **`init()` 與 `clear()`**：集中配置與釋放共用表頭、列／行哨兵陣列及所有非零節點，避免記憶體管理散落各處。
* **`insertNode()`**：依 `(row, col)` 遞增順序同步接回列與行循環串列；支援覆寫或累加模式，並於數值歸零時同步摘除節點、釋放記憶體與更新 `nnz`。
* **Rule of Three 防護**：以 `copyFrom()` 支援複製建構子與指派運算子，`operator=` 先檢查自我指派再呼叫 `clear()` 回收舊資源，避免淺拷貝與雙重釋放。

### 3. 矩陣運算與邊界策略
* **輸入與輸出（`operator>>`、`operator<<`）**：先清再建，依維度與非零三元組讀寫，維持列遞增、列內欄遞增；輸入或運算遇 `0` 則不建節點。
* **加法與減法（`operator+`、`operator-`）**：逐列以雙指標同步掃描合併或相減，同欄合併、異欄直接寫入。
* **乘法（`operator*`）**：配置單列累加陣列 `acc`，每列處理前以 `memset` 歸零並彙整內積，最後僅將非零結果寫入新矩陣。
* **轉置（`Transpose()`）**：走訪列串列並以 `(col, row, val)` 插入轉置矩陣，維持內部雙向循環結構一致。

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

***

### 1. 時間複雜度分析

設 $R, C$ 為矩陣列數與欄數，$\text{nnz}$ 為非零元素數量，$d_r, d_c$ 為列與行的平均非零元素數，$\text{nnz}_A, \text{nnz}_B, \text{nnz}_C$ 分別為 $A$、$B$ 與乘積矩陣的非零元素數。

| 操作 / 函式 | 時間複雜度 | 說明 |
| :--- | :--- | :--- |
| **`init()` / `clear()`** | $O(R + C + \text{nnz})$ | 初始化或釋放共用表頭、列／行哨兵陣列與所有非零節點。 |
| **`insertNode()`** | $O(d_r + d_c)$ | 需在目標列與目標行中尋找插入點或既有節點，並在歸零時同步摘除。 |
| **輸入 `operator>>`** | $O(R + C + \text{nnz}(d_r + d_c))$ | 逐筆讀入三元組並呼叫 `insertNode()` 接回列與行循環串列。 |
| **輸出 `operator<<`** | $O(R + \text{nnz})$ | 依列表頭走訪各列非零節點輸出。 |
| **拷貝建構子 / 指派 `operator=`** | $O(R + C + \text{nnz}(d_r + d_c))$ | 逐節點深拷貝（`operator=` 另含先前的 `clear()` 回收成本）。 |
| **解構子 `~Matrix()`** | $O(R + C + \text{nnz})$ | 呼叫 `clear()` 回收所有節點與哨兵。 |
| **加法 `operator+` / 減法 `operator-`** | $O(R + \text{nnz}_A + \text{nnz}_B + \text{cost}_{\text{ins}})$ | 逐列雙指標同步合併或相減，再插入結果矩陣。 |
| **乘法 `operator*`** | $O(R_A C_B + \sum \text{deg}_A \cdot \text{deg}_B + \text{nnz}_C)$ | 透過單列累加陣列 `acc` 彙整內積，避免重複走訪查表。 |
| **`Transpose()`** | $O(R + C + \text{nnz}(d_r + d_c))$ | 走訪各列節點並以 `(col, row, val)` 重新插入轉置矩陣。 |

### 2. 空間複雜度分析
* **常駐結構空間**：需 $O(R + C)$ 儲存列與行哨兵指標陣列，另以 $O(\text{nnz})$ 存放非零節點與 `rowLink`、`colLink` 指標。
* **乘法暫存空間**：`operator*` 每次運算配置長度為 $C_B$ 的 `acc` 陣列（$O(C_B)$），完成後立即 `delete[]`。

### 3. 與其他稀疏表示法比較及優化方向
* **對比三元組陣列 / 單向串列**：傳統三元組陣列在加法、減法與 Fast Transpose（$O(C + \text{nnz})$）上常數較低；十字鏈結串列因需同步維護雙向循環指標而有較高常數，但利於動態插入、刪除與行列雙向走訪。
* **`insertNode()` 重複掃描**：`copyFrom()`、加減法與轉置皆重新走訪列／行找位置；若在已知順序的建構或合併階段直接維護尾指標，可降低插入常數。
* **`memset` 歸零開銷**：當 $C_B$ 極大但乘積極稀疏時，每列 `memset` 會掃描整段 `acc`；改用索引紀錄或稀疏累加器可減少歸零範圍。
## 測試與驗證

***

### 1. 測試案例與預期輸出

假設測試矩陣 $A$ 與 $B$ 皆為 $3 \times 3$ 稀疏矩陣：
* 輸入 $A$：`3 3 3` 後接 `0 0 2`、`0 2 5`、`2 1 3`
* 輸入 $B$：`3 3 3` 後接 `0 2 -5`、`1 0 4`、`2 1 1`

| 測試項目 | 操作 / 輸入 | 預期輸出重點 | 驗證重點 |
| :--- | :--- | :--- | :--- |
| **輸入與輸出 (`>>`, `<<`)** | 讀入 $A$、$B$ 並輸出 | 維度 `3 3`、非零數 `3` 與依 `(row, col)` 排序的三元組 | 正確解析維度與非零項，且零值不建節點 |
| **零值消除與刪除** | `A + B`（位置 `(0, 2)` 為 `5 + (-5) = 0`） | 非零數減少，`(0, 2)` 不出現在輸出中 | 雙指標合併正確，且同格歸零時同步摘除列／行節點 |
| **減法 (`-`)** | `A - B` | 位置 `(0, 2)` 為 `10`，`(1, 0)` 為 `-4`，`(2, 1)` 為 `2` | 負號與差值處理正確，並更新 `nnz` |
| **乘法 (`*`)** | `A * B` | 維度 `3 3` 與正確乘積三元組 | 逐列以 `acc` 累加內積、跳過零列並釋放 `acc` |
| **轉置 (`Transpose`)** | `A.Transpose()` | 維度 `3 3`（非方陣則互換），`(0, 2, 5)` 變 `(2, 0, 5)` | `(row, col)` 交換與內部雙向循環串列一致 |
| **深拷貝與指派** | `Matrix C(A); D = B; A = A;` | `C` 等於 `A`、`D` 等於 `B`、`A` 維持原狀 | 獨立節點配置、自我指派防護與舊資源回收 |

### 2. 指標閉環與記憶體安全檢查
* **循環串列閉環**：空列／空行哨兵 `rowHead[i]`、`colHead[j]` 維持自環；插入與刪除後仍能從哨兵出發繞回自身。
* **邊界與洩漏檢查**：測試空矩陣（`0` 個非零項）、越界索引與多次加減乘轉置後解構，並以 AddressSanitizer / UndefinedBehaviorSanitizer 確認無洩漏與懸空指標。

### 3. 編譯與執行指令

```bash
g++ -std=c++17 -O2 -Wall -Wextra main.cpp -o matrix
./matrix < input.txt
```
## 結論

***

本作業以精簡標頭檔（`<cstring>` 與 `<iostream>`）完成稀疏矩陣十字鏈結串列類別 `Matrix` 的實作，涵蓋輸入輸出、深拷貝建構、指派運算、解構回收、加減乘與轉置等核心需求。

### 核心總結
* **結構一致**：共用表頭與列／行哨兵統一空串列與非空串列的操作邏輯，降低邊界特判複雜度。
* **零值衛生**：插入與運算皆同步更新 `nnz` 並移除歸零節點，避免冗餘儲存與斷鏈。
* **可測性佳**：搭配多組稀疏矩陣案例與 AddressSanitizer / UndefinedBehaviorSanitizer 可有效驗證指標閉環與記憶體安全。
## 申論及開發報告

***

### 一、 系統需求與設計申論

在稀疏矩陣的儲存與運算中，若直接以二維陣列表示，會因大量零元素造成嚴重的空間浪費與無效走訪；改採雙向循環的十字鏈結串列（Orthogonal Linked List）後，每個非零元素僅需以節點記錄 `(row, col, val)`，並同時以 `rowLink` 與 `colLink` 串接列、行循環串列，兼顧動態增刪彈性與行列雙向存取需求。

本實作以共用表頭節點 `head` 搭配 `rowHead`、`colHead` 哨兵陣列統一空串列與非空串列的邊界處理，並透過 `insertNode()` 在插入、覆寫或累加時同步維護兩條串列與 `nnz` 計數。在資源管理上，遵循 Rule of Three 實作複製建構子、指派運算子與解構子，避免淺拷貝、自我指派覆蓋與記憶體洩漏。

### 二、 開發歷程與實作紀錄

1. **標頭檔收斂與介面精簡**：依限制僅保留 `<cstring>` 與 `<iostream>`，移除未使用的標頭檔，並將 `Matrix` 的建構、複製、指派與解構流程集中於 `init()`、`copyFrom()` 與 `clear()`。
2. **雙向循環串列同步與歸零摘除**：在 `insertNode()` 中同時處理列串列插入、行串列插入與更新為 `0` 時的同步摘除，防止單邊斷鏈或殘留零節點。
3. **代數運算與轉置實作**：以雙指標完成 `operator+` 與 `operator-`，以單列累加陣列 `acc` 搭配 `memset` 完成 `operator*`，並以 `Transpose()` 交換 `(row, col)` 重建轉置矩陣。

### 三、 問題檢討與後續優化方向

* **題目規格與簽章對齊**：若課程評測嚴格要求課本式 `available-space list` 節點池、特定結尾三元組（如 `0 0 0`）或 `const` 簽章，需依助教規範微調對應函式。
* **維度防呆與例外處理**：目前算術運算子著重簡潔與可讀性，若用於更嚴格的測試環境，可補上維度不合時的例外檢查與明確錯誤訊息。
* **插入與乘法常數優化**：在已知順序的建構或合併情境下維護尾指標可減少重複掃描；若矩陣極大且乘積極稀疏，可改用稀疏累加器降低每列 `memset` 的開銷。
