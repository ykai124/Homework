#41443107
#include <cstring>
#include <iostream>

using namespace std;

class Matrix {
private:
    struct Node {
        int row, col;
        double val;
        Node* rowLink; // 同一列循環指標（指向同列下一個非零元素，尾端指回表頭）
        Node* colLink; // 同一行循環指標（指向同行下一個非零元素，尾端指回表頭）
        Node(int r = 0, int c = 0, double v = 0.0)
            : row(r), col(c), val(v), rowLink(this), colLink(this) {} // 初始化為自環
    };

    int rows, cols, nnz; // 矩陣列數、欄數、非零元素總數
    Node* head;          // 共用表頭節點（儲存維度資訊）
    Node** rowHead;      // 各列哨兵節點陣列
    Node** colHead;      // 各行哨兵節點陣列

    void init(int r, int c) {
        rows = r; cols = c; nnz = 0;
        head = new Node(r, c, 0.0); // 建立共用表頭節點

        rowHead = new Node*[rows];
        for (int i = 0; i < rows; ++i) rowHead[i] = new Node(i, -1, 0.0); // 每列建立循環起點

        colHead = new Node*[cols];
        for (int j = 0; j < cols; ++j) colHead[j] = new Node(-1, j, 0.0); // 每行建立循環起點
    }

    void clear() {
        if (!head) return;
        for (int i = 0; i < rows; ++i) {
            Node* cur = rowHead[i]->rowLink;
            while (cur != rowHead[i]) { // 沿列循環串列逐一釋放非零節點
                Node* nxt = cur->rowLink;
                delete cur;
                cur = nxt;
            }
            delete rowHead[i]; // 釋放該列哨兵
        }
        for (int j = 0; j < cols; ++j) delete colHead[j]; // 釋放各行哨兵
        delete[] rowHead;
        delete[] colHead;
        delete head;
        head = nullptr;
        rowHead = colHead = nullptr;
        rows = cols = nnz = 0;
    }

    void insertNode(int r, int c, double v, bool addMode = false) {
        if (r < 0 || r >= rows || c < 0 || c >= cols) return; // 邊界檢查

        // 在第 r 列中依 col 遞增尋找插入點或既有節點
        Node* rPrev = rowHead[r];
        Node* rCur = rPrev->rowLink;
        while (rCur != rowHead[r] && rCur->col < c) {
            rPrev = rCur;
            rCur = rCur->rowLink;
        }
        if (rCur != rowHead[r] && rCur->col == c) {
            if (addMode) rCur->val += v;
            else rCur->val = v;
            if (rCur->val == 0.0) { // 若值變為 0，需同時從列與行串列移除
                rPrev->rowLink = rCur->rowLink;
                Node* cPrev = colHead[c];
                Node* cCur = cPrev->colLink;
                while (cCur != colHead[c] && cCur != rCur) {
                    cPrev = cCur;
                    cCur = cCur->colLink;
                }
                if (cCur == rCur) cPrev->colLink = rCur->colLink;
                delete rCur;
                --nnz;
            }
            return;
        }
        if (v == 0.0) return; // 零元素不建節點

        // 插入列循環串列
        Node* n = new Node(r, c, v);
        n->rowLink = rCur;
        rPrev->rowLink = n;

        // 依 row 遞增插入行循環串列
        Node* cPrev = colHead[c];
        Node* cCur = cPrev->colLink;
        while (cCur != colHead[c] && cCur->row < r) {
            cPrev = cCur;
            cCur = cCur->colLink;
        }
        n->colLink = cCur;
        cPrev->colLink = n;
        ++nnz;
    }

    void copyFrom(const Matrix& a) {
        init(a.rows, a.cols);
        for (int i = 0; i < a.rows; ++i) {
            for (Node* p = a.rowHead[i]->rowLink; p != a.rowHead[i]; p = p->rowLink) {
                insertNode(p->row, p->col, p->val, false); // 深拷貝每個非零元素
            }
        }
    }

public:
    Matrix(int r = 0, int c = 0) : rows(0), cols(0), nnz(0), head(nullptr), rowHead(nullptr), colHead(nullptr) {
        init(r, c);
    }

    // (c) Copy Constructor
    Matrix(const Matrix& a) : rows(0), cols(0), nnz(0), head(nullptr), rowHead(nullptr), colHead(nullptr) {
        copyFrom(a);
    }

    // (d) Assignment Operator
    const Matrix& operator=(const Matrix& a) {
        if (this != &a) { // 防止自我賦值導致先 clear 再壞掉
            clear();
            copyFrom(a);
        }
        return *this;
    }

    // (e) Destructor
    ~Matrix() { clear(); }

    // (a) Input
    friend istream& operator>>(istream& is, Matrix& m) {
        int r, c, n;
        if (!(is >> r >> c >> n)) return is;
        m.clear();
        m.init(r, c);
        for (int k = 0; k < n; ++k) { // 逐筆讀入 (row, col, val) 並建鏈結
            int tr, tc;
            double tv;
            if (!(is >> tr >> tc >> tv)) break;
            m.insertNode(tr, tc, tv, false);
        }
        return is;
    }

    // (b) Output
    friend ostream& operator<<(ostream& os, const Matrix& m) {
        os << m.rows << " " << m.cols << " " << m.nnz << "\n";
        for (int i = 0; i < m.rows; ++i) { // 依列、列內依欄輸出非零元素
            for (Node* p = m.rowHead[i]->rowLink; p != m.rowHead[i]; p = p->rowLink) {
                os << p->row << " " << p->col << " " << p->val << "\n";
            }
        }
        return os;
    }

    // (f) Addition
    Matrix operator+(const Matrix& b) const {
        Matrix res(rows, cols);
        for (int i = 0; i < rows; ++i) { // 雙指標合併兩矩陣的第 i 列
            Node* pA = rowHead[i]->rowLink;
            Node* pB = b.rowHead[i]->rowLink;
            while (pA != rowHead[i] && pB != b.rowHead[i]) {
                if (pA->col < pB->col) { res.insertNode(pA->row, pA->col, pA->val); pA = pA->rowLink; }
                else if (pB->col < pA->col) { res.insertNode(pB->row, pB->col, pB->val); pB = pB->rowLink; }
                else { res.insertNode(pA->row, pA->col, pA->val + pB->val); pA = pA->rowLink; pB = pB->rowLink; }
            }
            while (pA != rowHead[i]) { res.insertNode(pA->row, pA->col, pA->val); pA = pA->rowLink; }
            while (pB != b.rowHead[i]) { res.insertNode(pB->row, pB->col, pB->val); pB = pB->rowLink; }
        }
        return res;
    }

    // (g) Subtraction
    Matrix operator-(const Matrix& b) const {
        Matrix res(rows, cols);
        for (int i = 0; i < rows; ++i) { // 雙指標相減兩矩陣的第 i 列
            Node* pA = rowHead[i]->rowLink;
            Node* pB = b.rowHead[i]->rowLink;
            while (pA != rowHead[i] && pB != b.rowHead[i]) {
                if (pA->col < pB->col) { res.insertNode(pA->row, pA->col, pA->val); pA = pA->rowLink; }
                else if (pB->col < pA->col) { res.insertNode(pB->row, pB->col, -pB->val); pB = pB->rowLink; }
                else { res.insertNode(pA->row, pA->col, pA->val - pB->val); pA = pA->rowLink; pB = pB->rowLink; }
            }
            while (pA != rowHead[i]) { res.insertNode(pA->row, pA->col, pA->val); pA = pA->rowLink; }
            while (pB != b.rowHead[i]) { res.insertNode(pB->row, pB->col, -pB->val); pB = pB->rowLink; }
        }
        return res;
    }

    // (h) Multiplication
    Matrix operator*(const Matrix& b) const {
        Matrix res(rows, b.cols);
        double* acc = new double[b.cols]; // 暫存單列對各欄的累加結果
        for (int i = 0; i < rows; ++i) {
            memset(acc, 0, sizeof(double) * b.cols); // 每列開始前歸零（需 <cstring>）
            for (Node* pA = rowHead[i]->rowLink; pA != rowHead[i]; pA = pA->rowLink) {
                int k = pA->col;
                for (Node* pB = b.rowHead[k]->rowLink; pB != b.rowHead[k]; pB = pB->rowLink) {
                    acc[pB->col] += pA->val * pB->val;
                }
            }
            for (int j = 0; j < b.cols; ++j) {
                if (acc[j] != 0.0) res.insertNode(i, j, acc[j]); // 只寫入非零乘積
            }
        }
        delete[] acc;
        return res;
    }

    // (i) Transpose
    Matrix Transpose() const {
        Matrix res(cols, rows);
        for (int i = 0; i < rows; ++i) { // 交換 (row, col) 並插入轉置矩陣
            for (Node* p = rowHead[i]->rowLink; p != rowHead[i]; p = p->rowLink) {
                res.insertNode(p->col, p->row, p->val);
            }
        }
        return res;
    }
};

int main() {
    Matrix A, B;
    if (cin >> A >> B) {
        cout << "A + B:\n" << (A + B);
        cout << "A - B:\n" << (A - B);
        cout << "A * B:\n" << (A * B);
        cout << "A^T:\n" << A.Transpose();
    }
    return 0;
}
