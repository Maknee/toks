/* The ID mask is needed only in the low four lanes. Save the generation in
 * the other four after each entry to K5 and after each return from K6. */
#ifdef TOKS_HOME_REGISTER_TAG
        vinserti128 ymm5, ymm5, xmmword ptr [rsp + S_TWV], 1
#endif
