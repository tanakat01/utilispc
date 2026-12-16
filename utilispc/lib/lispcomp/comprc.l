(mapc '("comp" "c-cd" "c-fix" "c-list" "c-map" "c-pred" "c-spec"
        "dump" "compile" "opt")
      #'(lambda (file)
          (loadfile (string-append system_lib_path "lispcomp/" file))))
