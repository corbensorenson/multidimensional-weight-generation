// Rows and channels coincide with the identity group.
template <bool reverse, class T>
void apply(const Shape &s, const vector<T> &q,
           std::conditional_t<reverse, const Inner<T>, Inner<T>> &y,
           vector<T> *grad) {
  for (int r = 0; r < s.rows; r++) {
    T sq = 0;
    for (int i = s.start[r]; i < s.start[r + 1]; i++) {
      auto &w = r < 7 ? y.stem[r][i - s.start[r]] : y.mix[i - s.off[1]];
      if constexpr (reverse)
        (*grad)[i] += w - q[i] * y.bias[r];
      else {
        w = q[i];
        sq += q[i] * q[i];
      }
    }
    if constexpr (!reverse)
      y.bias[r] = (1 - sq) / 2;
    for (int j = 0; j < 9; j++) {
      auto &k = y.kernel[r][j];
      int c = s.u + 3 * r;
      if (j == 0) {
        if constexpr (!reverse)
          k = 1;
      } else if (j < 4) {
        if constexpr (reverse)
          (*grad)[c + j - 1] += k;
        else
          k = q[c + j - 1];
      } else {
        int b = s.b + j - 4;
        if constexpr (reverse)
          (*grad)[b] += k;
        else
          k = q[b];
        for (int h = 0; h < 3; h++) {
          int t = b + 5 * (h + 1);
          if constexpr (reverse) {
            (*grad)[t] += k * q[c + h];
            (*grad)[c + h] += k * q[t];
          } else
            k += q[c + h] * q[t];
        }
      }
    }
  }
  for (int j = 0; j < 81; j++) {
    if constexpr (reverse)
      (*grad)[s.h + j] += y.score[j / 9][j % 9];
    else
      y.score[j / 9][j % 9] = q[s.h + j];
  }
}
