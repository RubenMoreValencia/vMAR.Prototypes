# Oraculo R PT-F1: carga las funciones EXACTAS del archivo R06 archivado.
# No hace source() de una reimplementacion C ni usa salidas C como referencia.
# Uso en RStudio:
#   Sys.setenv(IMG3232_REFERENCE_ZIP="/ruta/Img3232.DSNeuralRNAS.zip")
#   Sys.setenv(IMG128128_REFERENCE_ZIP="/ruta/Img128128.DSNeuralRNAS.zip")
#   source("reference/run_in_RStudio_PT_F1.R", encoding="UTF-8")

zip_path <- Sys.getenv("IMG3232_REFERENCE_ZIP", unset = "")
zip_128 <- Sys.getenv("IMG128128_REFERENCE_ZIP", unset = "")
if (!nzchar(zip_path) || !file.exists(zip_path)) {
  stop("Defina IMG3232_REFERENCE_ZIP con la ruta al ZIP R original congelado.")
}
if (!nzchar(zip_128) || !file.exists(zip_128)) {
  stop("Defina IMG128128_REFERENCE_ZIP con la ruta al ZIP R original congelado.")
}

archivo_interno <- "Img3232.DSNeuralRNAS/R/06_modelo_centroides_img3232.R"
sha_zip <- unname(tools::md5sum(zip_path)) # Diagnostico auxiliar, SHA256 externo es rector.
oraculo <- new.env(parent = baseenv())
source(unz(zip_path, archivo_interno), local = oraculo, encoding = "UTF-8")
oraculo_128 <- new.env(parent = baseenv())
source(unz(zip_128, "Img128128.DSNeuralRNAS/R/05_modelo_centroides_img128128.R"),
       local = oraculo_128, encoding = "UTF-8")

X_train <- matrix(c(1,1, 3,1, 6,5, 8,5), ncol=2L, byrow=TRUE)
y <- c("11", "11", "22", "22")
clases <- c("11", "22")
centroides <- do.call(rbind, lapply(clases, function(cl) {
  colMeans(X_train[y == cl, , drop=FALSE])
}))
rownames(centroides) <- clases

x <- matrix(c(2.5,1.5), nrow=1L)
scores <- oraculo$.score_centroides(x, centroides)
probs <- oraculo$.softmax_img3232(scores)
distancias <- -scores
pred <- colnames(scores)[max.col(scores, ties.method="first")]

scores_128 <- oraculo_128$.score_centroides_img128128(x,centroides)
probs_128 <- oraculo_128$.softmax_img128128(scores_128)
stopifnot(isTRUE(all.equal(unname(scores), unname(scores_128), tolerance=1e-12)))
stopifnot(isTRUE(all.equal(unname(probs), unname(probs_128), tolerance=1e-12)))

resultado <- data.frame(
  class_id = as.integer(clases),
  n = c(2L,2L),
  mu_1 = centroides[,1], mu_2 = centroides[,2],
  distance = as.numeric(distancias[1,]),
  score = as.numeric(scores[1,]),
  normalized_score = as.numeric(probs[1,]),
  predicted_class_id = as.integer(pred[1]),
  tie = c(0L,0L),
  row.names = NULL
)

directorio_salida <- file.path("evidence", "PT_F1")
dir.create(directorio_salida, recursive=TRUE, showWarnings=FALSE)
salida <- file.path(directorio_salida, "pt_f1_r.csv")
options(digits=17)
write.table(resultado, salida, sep=",", row.names=FALSE,
            col.names=TRUE, quote=FALSE, na="NA", dec=".")
salida_128 <- file.path(directorio_salida, "pt_f1_r128.csv")
resultado_128 <- resultado
resultado_128$distance <- as.numeric(-scores_128[1,])
resultado_128$score <- as.numeric(scores_128[1,])
resultado_128$normalized_score <- as.numeric(probs_128[1,])
write.table(resultado_128, salida_128, sep=",", row.names=FALSE,
            col.names=TRUE, quote=FALSE, na="NA", dec=".")
writeLines(capture.output(sessionInfo()), file.path(directorio_salida,"sessionInfo.txt"))
writeLines(Sys.getlocale(), file.path(directorio_salida,"locale.txt"))
cat("PT-F1 R32/R128 oracles PASS: rows=", nrow(resultado),
    " archive_md5_aux=", sha_zip, " output=", salida, "\n", sep="")
print(resultado)
