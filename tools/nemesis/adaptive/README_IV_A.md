# Némesis IV-A v1.4 — núcleo correctivo independiente

Código C99 para integrar en Pokémon Unholy Emerald. No es un parche binario ni un reemplazo ABI-compatible de los módulos IV-A de DeepSeek: no se localizaron sus fuentes en la búsqueda de la rama principal y no están disponibles aquí los headers completos I–III. Se mantienen fuera del repositorio para no interferir con Génesis. La API N14 es una interfaz explícita para adaptar esos módulos.

## Cambios y conexiones

| Módulo original | Sustitución / contrato |
|---|---|
| predictor | N14Model, N14_Observe*, N14_Predict. IDs de 16 bits, dos posiciones activas, slots observados explícitos, contadores saturados y probabilidades que suman 100. Solo eventos públicos; matchup y can_switch deben provenir de información legítimamente conocida. Si la legalidad de cambio no se conoce, tratarla como posible, no consultar reservas ocultas. |
| memory | N14Memory, N14_Log, N14_Loop, N14_PlanResult. Acciones concretas, huella de estado y progreso real; penalización reversible, no prohibición permanente. Inicializar a cero al inicio de combate. |
| risk | N14_Assess, N14_ChooseSacrifice. Distribuciones de daño en PS, orden probabilístico, precisión y residual fijo. La rutina real de cálculo de daño debe proporcionar los 16 resultados condicionales al acierto; el adaptador resuelve habilidades, mutaciones, artefactos, encantamientos, prioridad, velocidad, inmunidades y demás efectos. No duplicar el cálculo de combate. |
| chain | N14_BestChain y N14_ContinueChain. Dos ataques en el mismo turno, selección por utilidad contra el mejor ataque único, presupuesto y reserva de stamina, revalidación del objetivo original. El callback comprueba PP, legalidad, costes reales y cancelación por KO; no inventar grupos o bonus. |

## Integración con la ROM

1. Confirmar tipos, convenciones de snapshot e IDs de batalla de Némesis I–III. Mapear identificadores de Pokémon observados a índices locales estables; no exponer slots privados. Inicializar modelos de ambos lados apropiadamente y alimentar solo resultados visibles al jugador/entrenador. Tratar Ilusión, Transformación, movimientos copiados y cambios de forma mediante el adaptador; los cuatro IDs recordados son una aproximación y no equivalen a un moveset garantizado.
2. Usar la rutina de daño del motor en modo de consulta puro: no consumir RNG del combate, no mutar variables, no disparar scripts. Inyectar 16 rolls y precisión efectiva. N14_Assess supone dos ataques simples independientes, sin recoil, recuperación, efectos dependientes, múltiples golpes, protección ni interrupciones; estos casos requieren evaluación específica del adaptador o del simulador. En dobles, no sumar resultados de duelos como si fueran independientes cuando hay redirección, ataques de área o KO compartidos.
3. En cadenas, puntuar cada par ordenado con el mismo simulador del juego. El callback debe excluir movimientos de soporte, estado y campo, verificar que el Pokémon puede usar ambos ataques y contabilizar el segundo únicamente si el primero no hace KO. El plan exige presupuesto suficiente para ambos antes de iniciar. Si la ROM admite variantes de esa regla, ajustar el presupuesto al contrato real. Regenerar stamina una sola vez al final del turno, no entre ataques. N14_ContinueChain recibe un token único por ocupación del objetivo (no especie ni slot), verifica que no haya sustitución y exige legalidad actual. Costes/stamina se representan en 8 bits según la propuesta original; verificar el máximo real antes de integrar.
4. En memoria, generar una huella de estado a partir de PS, PP, stamina, cambios, boosts y estado de campo relevantes. `progressed` debe indicar avance táctico significativo, no simplemente cambio de número de turno. Los bucles son una señal de penalización, no una orden de prohibir la acción.
5. La utilidad de un sacrificio se compara en la misma escala que el valor futuro del Pokémon; el adaptador debe valorar matchup, entrada segura, soporte, hazards y condición de victoria. No sacrificar una pieza esencial automáticamente. Integrar las puntuaciones en el planificador existente.
6. Compilar con el toolchain real de la ROM, probar integración y medir ciclos ARM7TDMI, EWRAM y pila. No se declara compatibilidad ni rendimiento real de GBA hasta ese paso.

## Verificación local

`make test`, `make sanitize`, `make CC=clang test`. GCC y Clang aceptaron C99 estricto con -Werror. ASan/UBSan completaron los casos incluidos. El estimador O(16) coincidió con una enumeración exhaustiva de 578 combinaciones en 1.000 escenarios pseudoaleatorios reproducibles. Esto verifica el modelo matemático limitado, no el motor de daño real. Tamaños host: N14Model 268 B, N14Memory 130 B, N14Duel 78 B. No son mediciones en GBA. No usa malloc, FP ni recursión. Las divisiones de 64 bits deben medirse en ARM7TDMI.

Pendiente: adaptar I–III, pruebas de integración de cadenas y efectos reales, calibrar predicción con partidas reales, perfiles y dobles IV-B, integración IV-C. No se han subido commits.
