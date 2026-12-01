# Ejecutar en RStudio con wd=raiz PT-F3-F2.
# R32/R128 reconstruyen el entrenamiento completo: NO leen CSV C23.
base32 <- Sys.getenv("VMAR_R32_PROJECT_DIR", unset = "")
base128 <- Sys.getenv("VMAR_R128_PROJECT_DIR", unset = "")
if (!dir.exists(base32) || !dir.exists(base128))
  stop("Configure VMAR_R32_PROJECT_DIR y VMAR_R128_PROJECT_DIR con las carpetas R originales.")
r32 <- new.env(parent=globalenv());r128 <- new.env(parent=globalenv())
source(file.path(base32,"R","06_modelo_centroides_img3232.R"),local=r32)
source(file.path(base128,"R","05_modelo_centroides_img128128.R"),local=r128)
stopifnot(is.function(r32$.score_centroides),is.function(r32$.softmax_img3232),
          is.function(r128$.score_centroides_img128128),is.function(r128$.softmax_img128128))
cat("PT-F3-F2 originales R32/R128 cargados PASS\n")

base <- matrix(c(1,1,3,1,6,5,8,5),ncol=2,byrow=TRUE)
b1 <- matrix(c(2,2,9,5),ncol=2,byrow=TRUE)
b2 <- matrix(c(4,0,7,7),ncol=2,byrow=TRUE)
ybase <- c("11","11","22","22")
classes <- c("11","22")
cal <- matrix(c(2,1,2.5,1.5,7,5,7.5,5.5),ncol=2,byrow=TRUE)
ycal <- c("11","11","22","22")
queries <- matrix(c(2,1,3,1,4.5,3,7,5,5,4),ncol=2,byrow=TRUE)
origin_train <- c(101L,102L,201L,202L,601L,602L,603L,604L)
origin_cal <- c(301L,302L,401L,402L)
stopifnot(!any(origin_train %in% origin_cal))

oracle <- function(name,score_fun,softmax_fun,filename) {
  X <- rbind(base,b1);y <- c(ybase,"11","22")
  rows <- list()
  for(revision in 1:2) {
    if(revision==2L){X <- rbind(X,b2);y <- c(y,"11","22")}
    centroids <- do.call(rbind,lapply(classes,function(cl)
      colMeans(X[y==cl,,drop=FALSE])))
    rownames(centroids) <- classes
    radii <- vapply(classes,function(cl){
      subset <- X[y==cl,,drop=FALSE]
      norms <- sqrt(rowSums((subset-matrix(centroids[cl,],nrow(subset),2,
                                             byrow=TRUE))^2))
      as.numeric(stats::quantile(norms,0.9,type=7))
    },numeric(1))
    sc <- score_fun(cal,centroids)
    pc <- softmax_fun(sc)
    winners <- max.col(pc,ties.method="first")
    correct <- classes[winners]==ycal
    if(sum(correct)<2L)stop("Calibracion insuficiente")
    maxp <- apply(pc,1,max)
    margins <- apply(pc,1,function(z){w<-sort(z,decreasing=TRUE);w[1]-w[2]})
    floor_score <- as.numeric(stats::quantile(maxp[correct],.25,type=7))
    floor_margin <- as.numeric(stats::quantile(margins[correct],.25,type=7))

    sq <- score_fun(queries,centroids)
    pq <- softmax_fun(sq)
    D <- -sq
    iw <- max.col(pq,ties.method="first")
    best <- pq[cbind(seq_len(nrow(queries)),iw)]
    margin <- apply(pq,1,function(z){w<-sort(z,decreasing=TRUE);w[1]-w[2]})
    dist <- D[cbind(seq_len(nrow(queries)),iw)]
    radius <- radii[iw]
    confident <- best>=floor_score & margin>=floor_margin
    cautious <- !confident & dist<=radius
    decision <- ifelse(confident,1L,ifelse(cautious,2L,3L))
    rows[[revision]] <- data.frame(
      revision=rep(revision,5),case_id=seq_len(5),
      predicted_class_id=as.integer(classes[iw]),
      best_score=best,margin=margin,winning_distance=dist,winning_radius=radius,
      score_floor=rep(floor_score,5),margin_floor=rep(floor_margin,5),
      correct_calibration_rows=rep(sum(correct),5),
      decision=decision,reason=decision,calibration_revision=rep(revision,5))
  }
  result <- do.call(rbind,rows)
  dir.create(dirname(filename),recursive=TRUE,showWarnings=FALSE)
  previous <- getOption("digits");options(digits=17)
  on.exit(options(digits=previous),add=TRUE)
  write.table(result,filename,sep=",",quote=FALSE,row.names=FALSE,col.names=TRUE)
  cat(sprintf("PT-F3-F2 independent %s recalibration oracle PASS: rows=%d revisions=2 file=%s\n",
              name,nrow(result),filename))
  print(result)
  invisible(result)
}

resultado32 <- oracle("R32",r32$.score_centroides,r32$.softmax_img3232,
                      "evidence/PT_F3_F2/pt_f3_f2_r32.csv")
resultado128 <- oracle("R128",r128$.score_centroides_img128128,
                       r128$.softmax_img128128,
                       "evidence/PT_F3_F2/pt_f3_f2_r128.csv")
cat("PT-F3-F2 independent R32/R128 oracle PASS\n")
