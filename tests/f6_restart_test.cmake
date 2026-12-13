# Exercita F6 e F7 em processos separados num diretorio exclusivo.
string(RANDOM LENGTH 16 ALPHABET 0123456789abcdef SUFIXO)
set(DIRETORIO "${TEST_ROOT}/teste-f6-ação-${SUFIXO}")
file(MAKE_DIRECTORY "${DIRETORIO}")
foreach(FASE IN ITEMS criar verificar)
    execute_process(COMMAND "${TEST_EXECUTABLE}" "${FASE}"
        WORKING_DIRECTORY "${DIRETORIO}"
        RESULT_VARIABLE RESULTADO OUTPUT_VARIABLE SAIDA ERROR_VARIABLE ERRO)
    if(NOT RESULTADO STREQUAL "0")
        message(FATAL_ERROR "F6/F7 (${FASE}) falhou: ${RESULTADO}\n${SAIDA}\n${ERRO}")
    endif()
    message(STATUS "F6/F7 (${FASE}): ${SAIDA}")
endforeach()
