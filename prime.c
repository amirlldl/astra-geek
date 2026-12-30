int main() {
  puts("Primes up to 50");
  int n = 2;
  while (n <= 50) {
    int d = 2;
    int p = 1;
    while (d*d <= n) {
      if (n%d == 0) { p = 0; }
      d = d + 1;
    }
    if (p) { print(n); }
    n = n + 1;
  }
  return 0;
}
