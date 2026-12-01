# PT-F2: ejecutar con Source en RStudio, desde la raiz del paquete PT-F2.
# NO modifica los proyectos Img3232 / Img128128 ni el codigo matematico PT-F1.
base32 <- Sys.getenv("VMAR_R32_PROJECT_DIR", unset = "")
base128 <- Sys.getenv("VMAR_R128_PROJECT_DIR", unset = "")
if (!dir.exists(base32) || !dir.exists(base128))
  stop("Configure VMAR_R32_PROJECT_DIR y VMAR_R128_PROJECT_DIR con las carpetas R originales.")

r32 <- new.env(parent = globalenv())
r128 <- new.env(parent = globalenv())
source(file.path(base32, "R", "06_modelo_centroides_img3232.R"), local = r32)
source(file.path(base128, "R", "05_modelo_centroides_img128128.R"), local = r128)
stopifnot(is.function(r32$.score_centroides), is.function(r32$.softmax_img3232),
          is.function(r128$.score_centroides_img128128), is.function(r128$.softmax_img128128))
cat("PT-F2 funciones R originales R32 y R128 cargadas PASS\n")

train <- matrix(c(1,1,3,1,6,5,8,5), ncol = 2, byrow = TRUE)
ytrain <- c("11", "11", "22", "22")
origin_train <- c(101L,102L,201L,202L)
cal <- matrix(c(2,1,2.5,1.5,7,5,7.5,5.5), ncol = 2, byrow = TRUE)
ycal <- c("11", "11", "22", "22")
origin_cal <- c(301L,302L,401L,402L)
stopifnot(!any(origin_train %in% origin_cal))

classes <- c("11", "22")
centroids <- do.call(rbind, lapply(classes, function(label)
  colMeans(train[ytrain == label, , drop = FALSE])))
rownames(centroids) <- classes
queries <- matrix(c(2,1,3,1,4.5,3,7,5,5,4), ncol = 2, byrow = TRUE)

oracle <- function(label, score_fn, softmax_fn, output_path) {
  score_cal <- score_fn(cal, centroids)
  probs_cal <- softmax_fn(score_cal)
  correct <- classes[max.col(probs_cal, ties.method = "first")] == ycal
  if (sum(correct) < 2L) stop("Insuficientes aciertos: no hay calibracion valida")
  best_cal <- apply(probs_cal, 1, max)
  margin_cal <- apply(probs_cal, 1, function(z) {
    sorted <- sort(z, decreasing = TRUE)
    sorted[1] - sorted[2]
  })
  score_floor <- as.numeric(stats::quantile(best_cal[correct], 0.25, type = 7))
  margin_floor <- as.numeric(stats::quantile(margin_cal[correct], 0.25, type = 7))
  radii <- sapply(classes, function(cl) {
    ds <- sqrt(rowSums((train[ytrain == cl, , drop = FALSE] -
      matrix(centroids[cl, ], sum(ytrain == cl), 2, byrow = TRUE))^2))
    as.numeric(stats::quantile(ds, 0.90, type = 7))
  })

  scores <- score_fn(queries, centroids)
  probs <- softmax_fn(scores)
  distances <- -scores
  winner_index <- max.col(probs, ties.method = "first")
  best <- probs[cbind(seq_len(nrow(probs)), winner_index)]
  margin <- apply(probs, 1, function(z) {
    sorted <- sort(z, decreasing = TRUE)
    sorted[1] - sorted[2]
  })
  win_dist <- distances[cbind(seq_len(nrow(distances)), winner_index)]
  win_radius <- radii[winner_index]
  confident <- best >= score_floor & margin >= margin_floor
  cautious <- !confident & win_dist <= win_radius
  decision <- ifelse(confident, 1L, ifelse(cautious, 2L, 3L))
  reason <- decision
  result <- data.frame(
    case_id = seq_len(nrow(queries)),
    predicted_class_id = as.integer(classes[winner_index]),
    best_score = best,
    margin = margin,
    winning_distance = win_dist,
    winning_radius = win_radius,
    score_floor = rep(score_floor, nrow(queries)),
    margin_floor = rep(margin_floor, nrow(queries)),
    correct_calibration_rows = rep(sum(correct), nrow(queries)),
    decision = decision,
    reason = reason
  )
  dir.create(dirname(output_path), recursive = TRUE, showWarnings = FALSE)
  # print() en R usa precision visual reducida; CSV retiene 17 digitos.
  old_digits <- getOption("digits")
  options(digits = 17)
  on.exit(options(digits = old_digits), add = TRUE)
  write.table(result, file = output_path, sep = ",", row.names = FALSE,
              col.names = TRUE, quote = FALSE, na = "NA")
  cat(sprintf("PT-F2 oracle %s PASS: rows=%d, correct_calibration=%d, output=%s\n",
              label, nrow(result), sum(correct), output_path))
  print(result)
  invisible(result)
}

resultado32 <- oracle("R32", r32$.score_centroides, r32$.softmax_img3232,
                       "evidence/PT_F2/pt_f2_r32.csv")
resultado128 <- oracle("R128", r128$.score_centroides_img128128,
                        r128$.softmax_img128128, "evidence/PT_F2/pt_f2_r128.csv")
cat("PT-F2 independent R32/R128 oracle PASS\n")
