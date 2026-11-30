# Como contribuir

Regras curtas para o time trabalhar em paralelo sem quebrar a `main`.

## Fluxo

1. **Uma branch por issue**, criada a partir da `main` atualizada: `feat/<nome>`
   (ex.: `feat/escalonador-fcfs`, `feat/traducao-endereco`).
2. Abra um **Pull Request** para a `main` referenciando a issue no corpo: `Closes #N`.
3. **Pelo menos 1 revisão aprovada** de outro membro antes do merge na `main`.
   Ninguém faz push direto na `main`.
4. O código precisa compilar e estar comentado antes de pedir revisão.

## Commits

- Mensagens **em português**, no imperativo e curtas.
  Ex.: `Adiciona política LRU`, `Corrige cálculo do tempo de espera`.

## Issues bloqueadas

As dependências estão registradas como "blocked by" no GitHub, na seção
**Dependências** de cada issue e pela label `bloqueada`.

Quando fechar uma issue que bloqueia outra:

1. Abra cada issue destravada (aparece em "Blocking" na sua issue).
2. Se ela **não tiver outros bloqueios abertos**, remova a label `bloqueada`.
3. **Avise o responsável** com um comentário na issue destravada mencionando a pessoa.
